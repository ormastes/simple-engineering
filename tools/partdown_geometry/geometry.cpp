// partdown-geometry: the operations that Simple Engineering leaves to
// Open CASCADE. An optional program of its own: one job, one process.
//
//   partdown-geometry version
//   partdown-geometry run <job file>
//   partdown-geometry measure <file.step>     solids, volume and box of any STEP file
//
// A job is lines of words separated by one tab; lengths are millimetres. The
// first line is `job<tab>1`.
//   name    <text>                            the product in the STEP file
//   body    <file.step>                       one solid; faces keep their names
//   import  <id> <file.step>                  the same, faces named <id>.face1 ...
//   fillet  <id> <size> around <face>         the outer edges of a face
//   fillet  <id> <size> between <face> <face> the edges two faces share
//   bevel   <id> <size> ...                   likewise, 45 degrees
//   step    <file>                            what to write, after all steps
//   mesh    <file> <tolerance>                corners with six decimals
//
// Exit 0 means that every step gave one valid solid. Anything else is a
// refusal with one line on stderr, `<id><tab><reason>`, and no files.
#include <APIHeaderSection_MakeHeader.hxx>
#include <BRepBndLib.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepGProp.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepTools.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <GProp_GProps.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <Interface_Static.hxx>
#include <Message.hxx>
#include <Message_Messenger.hxx>
#include <Poly_Triangulation.hxx>
#include <STEPConstruct.hxx>
#include <STEPControl_Reader.hxx>
#include <STEPControl_Writer.hxx>
#include <Standard_Failure.hxx>
#include <Standard_Version.hxx>
#include <StepBasic_Product.hxx>
#include <StepData_StepModel.hxx>
#include <StepRepr_RepresentationItem.hxx>
#include <TCollection_HAsciiString.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_IndexedMap.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Wire.hxx>
#include <NCollection_List.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <Transfer_TransientProcess.hxx>
#include <XSControl_TransferReader.hxx>
#include <XSControl_TransferWriter.hxx>
#include <XSControl_WorkSession.hxx>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <vector>

struct Refusal { std::string step, why; };

using Words = std::vector<std::string>;
using ShapeMap = NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher>;
using OwnerMap = NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>;

// Faces in the order of the map; names[i] belongs to face i + 1.
struct Body {
    TopoDS_Shape shape;
    ShapeMap faces;
    std::vector<std::string> names;
};

static Words split(const std::string& line) {
    Words out(1);
    for (char c : line) { if (c == '\t') out.emplace_back(); else if (c != '\r') out.back() += c; }
    return out;
}

static double positive(const std::string& step, const std::string& raw) {
    size_t used = 0; double v = 0;
    try { v = std::stod(raw, &used); } catch (const std::exception&) { used = 0; }
    if (used == 0 || used != raw.size() || !std::isfinite(v) || v <= 0) throw Refusal{step, "not a length above zero: " + raw};
    return v;
}

static void checked(const Body& b, const std::string& step) {
    ShapeMap solids; TopExp::MapShapes(b.shape, TopAbs_SOLID, solids);
    if (solids.Extent() != 1) throw Refusal{step, "the result is " + std::to_string(solids.Extent()) + " solids and not one"};
    if (!BRepCheck_Analyzer(b.shape).IsValid()) throw Refusal{step, "the result is not a valid solid; try a smaller size"};
    GProp_GProps g; BRepGProp::VolumeProperties(b.shape, g);
    if (!(g.Mass() > 0)) throw Refusal{step, "the result has no volume"};
}

static Body read(const std::string& step, const std::string& path, bool own_names) {
    STEPControl_Reader r;
    if (r.ReadFile(path.c_str()) != IFSelect_RetDone) throw Refusal{step, "the STEP file could not be read"};
    r.TransferRoots();
    if (r.NbShapes() == 0) throw Refusal{step, "the STEP file holds no shape"};
    Body b; b.shape = r.OneShape();
    ShapeMap solids; TopExp::MapShapes(b.shape, TopAbs_SOLID, solids);
    if (solids.Extent() != 1) throw Refusal{step, "the STEP file holds " + std::to_string(solids.Extent()) + " solids; one is needed"};
    b.shape = solids(1);
    TopExp::MapShapes(b.shape, TopAbs_FACE, b.faces);
    auto transfer = r.WS()->TransferReader();
    for (int i = 1; i <= b.faces.Extent(); i++) {
        std::string name = step + ".face" + std::to_string(i);
        if (own_names) {
            auto item = Handle(StepRepr_RepresentationItem)::DownCast(transfer->EntityFromShapeResult(b.faces(i), 1));
            if (item.IsNull() || item->Name().IsNull() || item->Name()->Length() == 0) throw Refusal{step, "a face of the body has no name"};
            name = item->Name()->ToCString();
        }
        b.names.push_back(name);
    }
    checked(b, step);
    return b;
}

static TopoDS_Face face_named(const Body& b, const std::string& step, const std::string& name) {
    int found = 0;
    for (size_t i = 0; i < b.names.size(); i++) if (b.names[i] == name) { if (found) throw Refusal{step, name + " names several faces"}; found = int(i) + 1; }
    if (!found) throw Refusal{step, "there is no face " + name};
    return TopoDS::Face(b.faces(found));
}

static std::vector<TopoDS_Edge> chosen(const Body& b, const Words& w) {
    const std::string& step = w[1];
    ShapeMap edges;
    if (w.size() == 5 && w[3] == "around") {
        TopExp::MapShapes(BRepTools::OuterWire(face_named(b, step, w[4])), TopAbs_EDGE, edges);
    } else if (w.size() == 6 && w[3] == "between") {
        ShapeMap one, two;
        TopExp::MapShapes(face_named(b, step, w[4]), TopAbs_EDGE, one);
        TopExp::MapShapes(face_named(b, step, w[5]), TopAbs_EDGE, two);
        for (int i = 1; i <= one.Extent(); i++) if (two.Contains(one(i))) edges.Add(one(i));
    } else throw Refusal{step, "expected around <face> or between <face> <face>"};
    OwnerMap owners;
    TopExp::MapShapesAndAncestors(b.shape, TopAbs_EDGE, TopAbs_FACE, owners);
    std::vector<TopoDS_Edge> out;
    for (int i = 1; i <= edges.Extent(); i++) {
        // The seam of a round wall has the same face on both sides.
        const auto& two = owners.FindFromKey(edges(i));
        if (two.Extent() == 2 && !two.First().IsSame(two.Last())) out.push_back(TopoDS::Edge(edges(i)));
    }
    if (out.empty()) throw Refusal{step, "there is no such edge"};
    return out;
}

// Old faces keep their names; the new ones are <id>.face1, face2 ... in the order
// of the edges, then of the corners between them.
template <class Tool> static Body finished(const Body& b, Tool& tool, const std::string& step) {
    tool.Build();
    if (!tool.IsDone()) throw Refusal{step, "the edges cannot be worked at this size"};
    Body out; out.shape = tool.Shape();
    ShapeMap solids; TopExp::MapShapes(out.shape, TopAbs_SOLID, solids);
    if (solids.Extent() == 1) out.shape = solids(1);
    TopExp::MapShapes(out.shape, TopAbs_FACE, out.faces);
    out.names.assign(out.faces.Extent(), "");
    auto give = [&](const TopoDS_Shape& f, const std::string& name) {
        int at = out.faces.FindIndex(f);
        if (at == 0) return false;
        if (!out.names[at - 1].empty() && out.names[at - 1] != name) throw Refusal{step, "a face of the result comes from two faces"};
        out.names[at - 1] = name;
        return true;
    };
    for (int i = 1; i <= b.faces.Extent(); i++) {
        int parts = give(b.faces(i), b.names[i - 1]) ? 1 : 0;
        for (const TopoDS_Shape& f : tool.Modified(b.faces(i))) if (!f.IsSame(b.faces(i)) && give(f, b.names[i - 1])) parts++;
        if (parts > 1) throw Refusal{step, "the face " + b.names[i - 1] + " would fall into pieces"};
    }
    OwnerMap around; TopExp::MapShapesAndAncestors(b.shape, TopAbs_VERTEX, TopAbs_FACE, around);
    std::vector<std::set<std::string>> meets(out.names.size());
    int n = 0;
    for (TopAbs_ShapeEnum kind : {TopAbs_EDGE, TopAbs_VERTEX}) {
        ShapeMap from; TopExp::MapShapes(b.shape, kind, from);
        for (int i = 1; i <= from.Extent(); i++)
            for (const TopoDS_Shape& f : tool.Generated(from(i))) {
                int at = f.ShapeType() == TopAbs_FACE ? out.faces.FindIndex(f) : 0;
                if (!at || !out.names[at - 1].empty()) continue;
                out.names[at - 1] = step + ".face" + std::to_string(++n);
                ShapeMap ends; TopExp::MapShapes(from(i), TopAbs_VERTEX, ends);
                for (int k = 1; k <= ends.Extent(); k++)
                    for (const TopoDS_Shape& f0 : around.FindFromKey(ends(k))) meets[at - 1].insert(b.names[b.faces.FindIndex(f0) - 1]);
            }
    }
    for (const std::string& name : out.names) if (name.empty()) throw Refusal{step, "a face of the result has no origin"};
    // A new face may touch only what met at its edge. Where it runs into
    // another feature the library can give a valid solid of the wrong shape.
    OwnerMap sides; TopExp::MapShapesAndAncestors(out.shape, TopAbs_EDGE, TopAbs_FACE, sides);
    for (int i = 1; i <= sides.Extent(); i++)
        for (const TopoDS_Shape& f : sides(i))
            for (const TopoDS_Shape& g : sides(i)) {
                size_t one = out.faces.FindIndex(f) - 1, two = out.faces.FindIndex(g) - 1;
                if (!meets[one].empty() && meets[two].empty() && !meets[one].count(out.names[two])) throw Refusal{step, "it runs into " + out.names[two] + "; use a smaller size"};
            }
    checked(out, step);
    return out;
}

static Body worked(const Body& b, const Words& w) {
    if (w.size() < 5) throw Refusal{w.size() > 1 ? w[1] : "", "incomplete step"};
    double size = positive(w[1], w[2]);
    auto edges = chosen(b, w);
    if (w[0] == "fillet") { BRepFilletAPI_MakeFillet f(b.shape); for (auto& e : edges) f.Add(size, e); return finished(b, f, w[1]); }
    BRepFilletAPI_MakeChamfer c(b.shape); for (auto& e : edges) c.Add(size, e); return finished(b, c, w[1]);
}

static void write_step(const Body& b, const std::string& path, const std::string& name) {
    Interface_Static::SetCVal("write.step.schema", "AP242DIS");
    Interface_Static::SetCVal("write.step.unit", "MM");
    STEPControl_Writer w;
    if (w.Transfer(b.shape, STEPControl_ManifoldSolidBrep) != IFSelect_RetDone) throw Refusal{"", "the solid could not be translated to STEP"};
    auto finder = w.WS()->TransferWriter()->FinderProcess();
    for (int i = 1; i <= b.faces.Extent(); i++) {
        auto item = STEPConstruct::FindEntity(finder, b.faces(i));
        if (item.IsNull()) throw Refusal{"", "a face was lost on the way to STEP"};
        item->SetName(new TCollection_HAsciiString(b.names[i - 1].c_str()));
    }
    // The same part gives the same file: no clock, and the name of the part.
    Handle(TCollection_HAsciiString) title = new TCollection_HAsciiString(name.c_str());
    for (int i = 1; i <= w.Model()->NbEntities(); i++) {
        auto product = Handle(StepBasic_Product)::DownCast(w.Model()->Value(i));
        if (!product.IsNull()) { product->SetId(title); product->SetName(title); }
    }
    APIHeaderSection_MakeHeader header(w.Model());
    header.SetName(title); header.SetTimeStamp(new TCollection_HAsciiString("1970-01-01T00:00:00"));
    if (w.Write(path.c_str()) != IFSelect_RetDone) throw Refusal{"", "the STEP file could not be written"};
    // What was written has to be the same solid.
    Body again = read("", path, true);
    GProp_GProps one, two; BRepGProp::VolumeProperties(b.shape, one); BRepGProp::VolumeProperties(again.shape, two);
    if (again.faces.Extent() != b.faces.Extent() || std::fabs(one.Mass() - two.Mass()) > 1e-6 * one.Mass()) throw Refusal{"", "the written STEP file does not read back as the same solid"};
}

static void write_mesh(const Body& b, const std::string& path, double tolerance) {
    BRepMesh_IncrementalMesh mesher(b.shape, tolerance, false, 0.35);
    if (!mesher.IsDone()) throw Refusal{"", "the solid could not be meshed"};
    std::ofstream out(path); out.precision(6); out << std::fixed;
    for (int i = 1; i <= b.faces.Extent(); i++) {
        TopLoc_Location place; auto t = BRep_Tool::Triangulation(TopoDS::Face(b.faces(i)), place);
        if (t.IsNull()) throw Refusal{"", "the face " + b.names[i - 1] + " could not be meshed"};
        out << "face\t" << b.names[i - 1] << "\n";
        for (int k = 1; k <= t->NbTriangles(); k++) {
            int c[3]; t->Triangle(k).Get(c[0], c[1], c[2]);
            if (b.faces(i).Orientation() == TopAbs_REVERSED) std::swap(c[1], c[2]);
            for (int j = 0; j < 3; j++) { gp_Pnt p = t->Node(c[j]).Transformed(place.Transformation()); out << p.X() << "\t" << p.Y() << "\t" << p.Z() << (j < 2 ? "\t" : "\n"); }
        }
    }
    out.close();
    if (!out) throw Refusal{"", "the mesh could not be written"};
}

static void measured(const TopoDS_Shape& shape) {
    GProp_GProps g; BRepGProp::VolumeProperties(shape, g);
    Bnd_Box box; BRepBndLib::AddOptimal(shape, box, false, false);
    double v[6]; box.Get(v[0], v[1], v[2], v[3], v[4], v[5]);
    printf("by\tOpen CASCADE %s\nvolume\t%.9f\nbox", OCC_VERSION_COMPLETE, g.Mass());
    for (double x : v) printf("\t%.6f", x);
    printf("\n");
}

// Every body counts where it stands, so a part used twice counts twice.
static void measure(const std::string& path) {
    STEPControl_Reader r;
    if (r.ReadFile(path.c_str()) != IFSelect_RetDone) throw Refusal{"", "the STEP file could not be read"};
    r.TransferRoots();
    if (r.NbShapes() == 0) throw Refusal{"", "the STEP file holds no shape"};
    TopoDS_Shape all = r.OneShape();
    if (!BRepCheck_Analyzer(all).IsValid()) throw Refusal{"", "the STEP file holds a shape that is not valid"};
    int solids = 0; for (TopExp_Explorer e(all, TopAbs_SOLID); e.More(); e.Next()) solids++;
    measured(all);
    printf("solids\t%d\ndone\n", solids);
}

static void report(const Body& b) {
    measured(b.shape);
    for (auto& n : b.names) printf("face\t%s\n", n.c_str());
    printf("done\n");
}

int main(int n, char** a) {
    std::string verb = n > 1 ? a[1] : "";
    if (verb == "version" && n == 2) { printf("partdown-geometry 1\nOpen CASCADE %s\n", OCC_VERSION_COMPLETE); return 0; }
    if ((verb != "run" && verb != "measure") || n != 3) { fprintf(stderr, "usage: partdown-geometry version | run <job file> | measure <file.step>\n"); return 2; }
    // The library reports on stdout, which belongs to the answer.
    Message::DefaultMessenger()->ChangePrinters().Clear();
    std::set<std::string> made; std::string at;
    try {
        if (verb == "measure") { measure(a[2]); return 0; }
        std::ifstream job(a[2]); if (!job) throw Refusal{"", "the job file could not be read"};
        Body b; std::vector<Words> outputs; std::string line, name = "part";
        if (!std::getline(job, line) || split(line) != Words{"job", "1"}) throw Refusal{"", "this program reads jobs of version 1"};
        while (std::getline(job, line)) {
            Words w = split(line); at = w.size() > 1 ? w[1] : "";
            if (w[0].empty()) continue;
            if (w[0] == "name" && w.size() == 2) name = w[1];
            else if (w[0] == "step" && w.size() == 2) outputs.push_back(w);
            else if (w[0] == "mesh" && w.size() == 3) outputs.push_back(w);
            else if (w[0] == "body" && w.size() == 2 && b.shape.IsNull()) b = read("", w[1], true);
            else if (w[0] == "import" && w.size() == 3 && b.shape.IsNull()) b = read(w[1], w[2], false);
            else if ((w[0] == "fillet" || w[0] == "bevel") && !b.shape.IsNull()) b = worked(b, w);
            else throw Refusal{at, "unknown or misplaced step " + w[0]};
        }
        if (b.shape.IsNull()) throw Refusal{"", "the job has no body"};
        at = "";
        for (auto& w : outputs) { made.insert(w[1]); if (w[0] == "step") write_step(b, w[1], name); else write_mesh(b, w[1], positive("", w[2])); }
        report(b);
        return 0;
    } catch (const Refusal& r) { fprintf(stderr, "%s\t%s\n", r.step.c_str(), r.why.c_str());
    } catch (const Standard_Failure& f) { fprintf(stderr, "%s\tOpen CASCADE failed: %s\n", at.c_str(), f.what());
    } catch (const std::exception& e) { fprintf(stderr, "%s\t%s\n", at.c_str(), e.what()); }
    for (auto& path : made) std::remove(path.c_str());
    return 1;
}
