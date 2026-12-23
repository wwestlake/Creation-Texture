#pragma once

#include <juce_graphics/juce_graphics.h>
#include <node_system/graph.h>
#include <node_system/type_registry.h>
#include <node_system/symbol_nodes.h>
#include <node_system/graph_nodes.h>
#include <node_system/flow_nodes.h>
#include <node_system/struct_nodes.h>

#include "SurfaceMaps.h"
#include "Drawing.h"

#include <functional>
#include <map>
#include <memory>

// Image Graph (docs/REQUIREMENTS.md section 4b): images made and processed by nodes. No UI.
//
// A node type is a Definition - its descriptor (name, category, pins) and an evaluate function that does the pixel
// work through FRust. Definitions are kept apart from the graph engine so they can move to research's general node
// system later. Image wires use the node system's Texture data type; a node's settings are its unwired input pins.
//
// The Evaluator computes on demand: asking for one output computes only what it depends on, and each node's
// result is cached under a signature of its type, settings and inputs, so changing a setting recomputes only what
// is downstream. A node computes only the outputs somebody asked for.
namespace image_graph
{
struct Image
{
    int width = 0;
    int height = 0;
    std::vector<float> rgba; // linear light, straight alpha
    bool data = false;       // values are data (normal, height, roughness...), not colour: shown without sRGB
    // Data that is several channels at once - a normal map's vector, a packed ORM map - rather than one scalar. Set by the
    // node that makes it (never guessed from pixels), so even a perfectly flat normal map keeps all its channels.
    bool multiChannel = false;
    // Which convention a tangent-space normal map is in: 0 unknown, 1 OpenGL (green up), 2 DirectX (green down). Set only by the node
    // that makes the normal map (Surface Map), from its directX setting, so publishing can tag the asset normal:opengl|directx.
    int normalConvention = 0;
};
using ImagePtr = std::shared_ptr<const Image>;

// A struct's value (shared/NodeSystem/TYPES.md) as it flows along a wire: each member by its pin name, kept the way
// that kind of value is kept everywhere else. Never changed once made - Set Members makes a new one.
//
// The same holds an enum value whose variant carries data (the sum type): `variant` says which, and the members are
// what that variant carries. Such a value travels alongside its variant number, which every plain integer use reads.
struct StructValue
{
    std::string type;
    int variant = -1; // an enum value: which variant; -1 for a struct
    std::map<std::string, ce::node_system::PinDefaultValue> values;
    std::map<std::string, std::shared_ptr<const Image>> images;
    std::map<std::string, drawing::DrawingPtr> drawings;
    std::map<std::string, drawing::BrushPtr> brushes;
    std::map<std::string, std::shared_ptr<const StructValue>> structs;
};
using StructPtr = std::shared_ptr<const StructValue>;

// What the evaluator needs from the app.
struct Host
{
    // A project image by logical path, as a linear-light image (null if it cannot be read).
    std::function<ImagePtr(const juce::String& logicalPath)> loadImage;
    // Values for the graph's params, by symbol id, set from outside (an Automation, the LLM). They win over the
    // param's own default (shared/NodeSystem/SYMBOLS.md).
    std::map<std::string, ce::node_system::PinDefaultValue> paramOverrides;

    // A saved image graph by project path, for Graph nodes (shared/NodeSystem/GRAPH_TYPES.md): the graph, and its
    // saved text so a change to it is noticed. A null graph if it cannot be read.
    struct LoadedGraph
    {
        std::shared_ptr<const ce::node_system::Graph> graph;
        std::string text;
        juce::String error;
    };
    std::function<LoadedGraph(const juce::String& logicalPath)> loadGraph;

    // Set when this evaluator runs a graph that a Graph node uses: the images wired into the Graph node, by the name of
    // the Graph Input node they feed, and keys that change when those images do.
    std::map<std::string, ImagePtr> graphInputs;
    std::map<std::string, std::string> graphInputKeys;
    int depth = 0; // graphs used inside graphs, to stop a graph that uses itself

    // The project's structs and enums (the graph's own are in the graph), for struct and enum nodes and params.
    std::vector<ce::node_system::StructDef> structs;
    std::vector<ce::node_system::EnumDef> enums;
};

// An image graph document (.imggraph.json): its format name, and reading one into a graph typed as an image graph.
inline constexpr const char* kGraphDocumentFormat = "djehuti-image-graph";
Host::LoadedGraph readGraphDocument(const juce::String& json);

class Routines; // the compiled FRust routines

struct Context
{
    const ce::node_system::Node& node;
    const Host& host;
    Routines& routines;
    surface_maps::Engine& surfaceMaps;
    std::map<std::string, ImagePtr> inputs;     // wired image inputs, by pin name (missing = not wired)
    std::vector<std::string> wantedOutputs;     // the outputs somebody asked for
    // Settings wired from another node (a Get node, a Value node...): they replace the typed-in value.
    std::map<std::string, ce::node_system::PinDefaultValue> wiredValues;
    // Non-image outputs this node produces (Value nodes).
    std::map<std::string, ce::node_system::PinDefaultValue> valueOutputs;
    // Wired Drawing and Brush inputs, by pin name, and the ones this node produces (section 5: Drawing).
    std::map<std::string, drawing::DrawingPtr> drawings;
    std::map<std::string, drawing::BrushPtr> brushes;
    std::map<std::string, drawing::DrawingPtr> drawingOutputs;
    std::map<std::string, drawing::BrushPtr> brushOutputs;
    // The graph being evaluated, for nodes that read its Variables (Draw Script).
    const ce::node_system::Graph* graph = nullptr;
    // Wired struct inputs, by pin name, and the ones this node produces (TYPES.md).
    std::map<std::string, StructPtr> structs;
    std::map<std::string, StructPtr> structOutputs;

    // The graph's number, integer and toggle Variables by id, with params' outside values applied (toggles are 0 / 1).
    std::map<std::string, double> numericVariables() const;

    // A setting: its wired value if one is wired in, else the value typed into the node.
    const ce::node_system::PinDefaultValue* setting(const std::string& pin) const;

    float number(const std::string& pin, float fallback) const;
    int integer(const std::string& pin, int fallback) const;
    bool flag(const std::string& pin, bool fallback) const;
    // A colour setting as full-precision floats (juce::Colour would round it to 8 bits).
    ce::node_system::Vec3Default colour(const std::string& pin, ce::node_system::Vec3Default fallback) const;
    juce::String text(const std::string& pin) const;
    bool wants(const std::string& output) const;
};

struct Definition
{
    ce::node_system::NodeTypeDescriptor descriptor;
    std::function<bool(Context&, std::map<std::string, ImagePtr>& outputs, juce::String& error)> evaluate;
    // Reads the graph's Variables, so its cached result depends on them too.
    bool readsVariables = false;
    // Reads the images a Graph node passes in (Graph Input), so its cached result depends on them too.
    bool readsGraphInputs = false;
};

// The Image Graph's graph type (shared/NodeSystem/GRAPH_TYPES.md): every node in this library belongs in it.
inline constexpr const char* kImageDiagram = "image";

class Library final
{
public:
    Library();
    void registerTypes(ce::node_system::NodeTypeRegistry& registry) const;
    const Definition* find(const std::string& typeName) const;
    const std::vector<Definition>& all() const noexcept { return definitions; }
    // The named choices the nodes' integer settings use (shared/NodeSystem/enums.h).
    const std::vector<ce::node_system::EnumDef>& getEnums() const noexcept { return enums; }

private:
    std::vector<Definition> definitions;
    std::vector<ce::node_system::EnumDef> enums;
};

class Evaluator final
{
public:
    Evaluator(const Library& library, Host host);
    ~Evaluator();
    Evaluator(const Evaluator&) = delete;
    Evaluator& operator=(const Evaluator&) = delete;

    bool isReady() const noexcept;
    juce::String getError() const;

    // The image on one output of one node, computing whatever it depends on. Null with an error if it cannot.
    ImagePtr evaluate(const ce::node_system::Graph& graph, ce::node_system::NodeId node, const std::string& output, juce::String& error);
    // A non-image output (a Get node's or a Value node's value).
    bool evaluateValue(const ce::node_system::Graph& graph, ce::node_system::NodeId node, const std::string& output,
                       ce::node_system::PinDefaultValue& value, juce::String& error);
    // A Drawing output (what a shape or drawing node makes), for showing it over the canvas.
    drawing::DrawingPtr evaluateDrawing(const ce::node_system::Graph& graph, ce::node_system::NodeId node, const std::string& output,
                                        juce::String& error);
    Host& getHost() noexcept { return host; }
    // The case a Switch or Route picks now (shared/NodeSystem/FLOW.md), or "" if its selector cannot be read.
    std::string flowChosenCase(const ce::node_system::Graph& graph, ce::node_system::NodeId node, juce::String& error);

    // Forget cached results (for example after the project's images change).
    void clearCache();

private:
    struct Cached
    {
        std::string signature;
        std::map<std::string, ImagePtr> outputs;
        std::map<std::string, ce::node_system::PinDefaultValue> values;
        std::map<std::string, drawing::DrawingPtr> drawings;
        std::map<std::string, drawing::BrushPtr> brushes;
        std::map<std::string, StructPtr> structs;
    };

    bool evaluateNode(const ce::node_system::Graph& graph, ce::node_system::NodeId node, const std::vector<std::string>& wanted,
                      std::string& signatureOut, juce::String& error, int depth);
    // A Switch or Route (FLOW.md): the selector first, then only the chosen case.
    bool evaluateFlowNode(const ce::node_system::Graph& graph, const ce::node_system::Node& node, ce::node_system::FlowKind kind,
                          const std::vector<std::string>& wanted, std::string& signatureOut, juce::String& error, int depth);
    bool readSelector(const ce::node_system::Graph& graph, const ce::node_system::Node& node, ce::node_system::PinDefaultValue& selector,
                      std::string& signature, juce::String& error, int depth);
    // Make Struct, Break Struct, Set Members, Get Member (TYPES.md): no FRust, just members moved about.
    bool evaluateStructNode(const ce::node_system::Graph& graph, ce::node_system::StructNodeKind kind, Context& context,
                            std::map<std::string, ImagePtr>& outputs, juce::String& error);
    // Make Variant and Match (TYPES.md): an enum value with what it carries, and taking one apart.
    bool evaluateEnumNode(const ce::node_system::Graph& graph, ce::node_system::EnumNodeKind kind, Context& context,
                          std::map<std::string, ImagePtr>& outputs, juce::String& error);
    // A struct or enum by name, the graph's own first, then the project's (and the library's built-in enums).
    const ce::node_system::StructDef* findStruct(const ce::node_system::Graph& graph, const std::string& name) const;
    const ce::node_system::EnumDef* findEnum(const ce::node_system::Graph& graph, const std::string& name) const;
    // True for a pin of an enum whose values carry data: its full value travels alongside its number.
    bool carriesValues(const ce::node_system::Graph& graph, const ce::node_system::PinTypeDesc& type) const;
    // A struct with its members' default values; a param's member values (in member order) over them if given.
    StructPtr structWithDefaults(const ce::node_system::Graph& graph, const ce::node_system::StructDef& def,
                                 const std::vector<ce::node_system::PinDefaultValue>* memberValues, int depth) const;
    // An enum value: the variant, carrying its fields' defaults, or the given values (in field order) over them.
    StructPtr enumWithDefaults(const ce::node_system::Graph& graph, const ce::node_system::EnumDef& def, int variant,
                               const std::vector<ce::node_system::PinDefaultValue>* fieldValues, int depth) const;
    // One member's default, by its type, into a struct or enum value.
    void putDefault(const ce::node_system::Graph& graph, StructValue& into, const std::string& key, const ce::node_system::PinTypeDesc& type,
                    const ce::node_system::PinDefaultValue& value, int depth) const;
    // A member from a node's input pin (wired, else typed in) into a value; a member out of a value onto an output pin.
    void takeMember(const ce::node_system::Graph& graph, Context& context, const ce::node_system::Pin& pin, StructValue& into) const;
    bool giveMember(const StructValue& from, const std::string& key, const ce::node_system::Pin& out, Context& context,
                    std::map<std::string, ImagePtr>& outputs, juce::String& error) const;
    // A Graph node: runs the graph it uses, with its params and Graph Inputs set from the node's inputs.
    bool evaluateGraphNode(const ce::node_system::Node& node, const Host::LoadedGraph& used, Context& context,
                           std::map<std::string, ImagePtr>& outputs, juce::String& error);

    // An evaluator for a graph used by a Graph node, sharing the compiled FRust (compiling it again would take seconds).
    Evaluator(const Library& library, Host host, std::shared_ptr<Routines> routines, std::shared_ptr<surface_maps::Engine> surfaceMaps);

    struct Used
    {
        std::string text;
        std::unique_ptr<Evaluator> evaluator;
    };

    const Library& library;
    Host host;
    std::shared_ptr<Routines> routines;
    std::shared_ptr<surface_maps::Engine> surfaceMaps;
    std::map<ce::node_system::NodeId, Cached> cache;
    std::map<std::string, Used> used; // by path
};

// Display helpers.
juce::Image toDisplayImage(const Image& image); // linear -> sRGB juce::Image

// How an image is stored when it is rendered to a project image, decided by what the image IS (its tags), never by its pixels:
//   colour  - 8-bit RGBA PNG, sRGB.
//   vector  - data with several channels (a normal map, a packed ORM map): 8-bit RGBA PNG keeping every channel, even if flat.
//   scalar  - single-channel data (height, roughness, occlusion...): 16-bit grey PNG.
enum class OutputEncoding { colour, vector, scalar };
OutputEncoding outputEncodingOf(const Image& image);
bool encodeOutputPng(const Image& image, juce::MemoryBlock& png);
ImagePtr fromDisplayImage(const juce::Image& image);
}
