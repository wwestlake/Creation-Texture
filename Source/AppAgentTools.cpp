// The Virtual Engineer's app-level tools in Texture: which projects there are, which is open, and opening one. The graph
// tools (GraphAgentTools.cpp) open, save and render within the open project; with these, an agent can do a whole job
// - open the project, build or open a graph, render its outputs, save - without anyone at the keyboard.

#include "MainComponent.h"
#include <creation/assets/ProjectContainerService.h>
#include <creation/assets/ProjectWorkspaceService.h>

namespace agent = creation::agent;

namespace
{
juce::var schema(const char* json)
{
    return juce::JSON::parse(juce::String(json));
}
} // namespace

void MainComponent::registerAppAgentTools()
{
    using Done = std::function<void(agent::ToolResult)>;
    auto add = [this](agent::ToolDefinition definition, agent::ToolHandler handler) {
        juce::String error;
        if (! engineer.addTool(std::move(definition), std::move(handler), error))
            jassertfalse; // a definition here is wrong: error says how
    };

    add({ "texture.project.list", "List projects",
          "The suite's projects: id, name, when each was last changed, and which one is open. Open one with texture.project.open.",
          schema(R"({"type":"object","properties":{},"additionalProperties":false})"), agent::Effect::read },
        [this](const juce::var&, Done done) {
            juce::String error;
            creation::suite::SuiteSettingsStore store;
            const auto settings = store.load(error);
            if (error.isNotEmpty())
                return done(agent::ToolResult::failure("no_settings", "Could not read the suite settings: " + error));
            const auto projects = creation::assets::ProjectContainerService::listProjects(settings, error);
            if (error.isNotEmpty() && projects.isEmpty())
                return done(agent::ToolResult::failure("no_projects", "Could not list the projects: " + error));
            juce::Array<juce::var> list;
            for (const auto& project : projects)
            {
                auto* entry = new juce::DynamicObject();
                entry->setProperty("id", project.projectId);
                entry->setProperty("name", project.manifest.projectName);
                entry->setProperty("modified", project.manifest.modifiedAt.toISO8601(true));
                entry->setProperty("open", projectSession.isValid() && projectSession.getManifest().projectId == project.projectId);
                list.add(juce::var(entry));
            }
            auto* body = new juce::DynamicObject();
            body->setProperty("projects", juce::var(list));
            done(agent::ToolResult::success(juce::var(body)));
        });

    add({ "texture.project.current", "The open project",
          "The project that is open now (id and name) and the graph open in it, or that none is open.",
          schema(R"({"type":"object","properties":{},"additionalProperties":false})"), agent::Effect::read },
        [this](const juce::var&, Done done) {
            auto* body = new juce::DynamicObject();
            body->setProperty("open", projectSession.isValid());
            if (projectSession.isValid())
            {
                body->setProperty("id", projectSession.getManifest().projectId);
                body->setProperty("name", projectSession.getManifest().projectName);
            }
            body->setProperty("graph", graphEditor.getGraphName());
            body->setProperty("graphKind", graphEditor.isMaterial() ? "material" : "image");
            body->setProperty("unsavedChanges", graphEditor.hasUnsavedEdits());
            done(agent::ToolResult::success(juce::var(body)));
        });

    add({ "texture.project.open", "Open a project",
          "Opens a project by its id from texture.project.list, in place of the open one, and starts a new image graph in it. "
          "Refused if the open graph has unsaved changes (save it with texture.graph.save first).",
          schema(R"({"type":"object","properties":{"projectId":{"type":"string","maxLength":200}},"required":["projectId"],"additionalProperties":false})"),
          agent::Effect::write },
        [this](const juce::var& args, Done done) {
            const auto projectId = args.getProperty("projectId", {}).toString().trim();
            if (projectId.isEmpty())
                return done(agent::ToolResult::failure("no_project", "Give the id of a project.", "Call texture.project.list."));
            if (graphEditor.hasUnsavedEdits())
                return done(agent::ToolResult::failure("unsaved_changes", "The open graph has changes that are not saved.",
                                                       "Save it with texture.graph.save, or ask the user whether to discard them."));
            juce::String error;
            if (! openProject(projectId, error, true))
                return done(agent::ToolResult::failure("not_opened", "Could not open project " + projectId + ": " + error,
                                                       "Call texture.project.list for the projects' ids."));
            auto* body = new juce::DynamicObject();
            body->setProperty("id", projectSession.getManifest().projectId);
            body->setProperty("name", projectSession.getManifest().projectName);
            done(agent::ToolResult::success(juce::var(body), { "opened project " + projectSession.getManifest().projectName }));
        });
}
