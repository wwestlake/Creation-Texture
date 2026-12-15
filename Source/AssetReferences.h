#pragma once

#include <JuceHeader.h>
#include <creation/assets/ProjectSession.h>

// How Texture names a project asset wherever it stores one: `asset:<id>`, the same form the Engine's material graphs and
// game UI documents use (Creation-Engine Source/Material/MaterialAssets.h). A reference survives the asset being renamed
// or moved, and the Engine resolves it through the project's asset catalog, so a graph Texture saves is one the Engine
// can read without translation.
//
// Graphs saved before this change hold project paths ("Assets/Source/rock.png"). Those still resolve, and are upgraded
// to references when the graph is opened or saved (see upgradeImageReference).
namespace asset_refs
{
inline constexpr const char* prefix = "asset:";

bool isReference(const juce::String& text);

// `asset:asset:<id>`: the form written before the single-prefix rule (Engine Step 9). It names nothing.
bool isDoublePrefixed(const juce::String& text);

// `asset:<id>`, or the id itself when it already starts with "asset:" (every Suite catalog id). The stable asset id, not one version's id: a Texture graph is a recipe that follows its inputs when they
// are updated. The Engine resolves either (findByVersionId, then findById).
juce::String make(const creation::assets::AssetDescriptor& asset);

// The catalog entry a reference (or a legacy project path) names, or nullptr.
const creation::assets::AssetDescriptor* find(const creation::assets::ProjectSession* session, const juce::String& referenceOrPath);

// The project path to read for a reference or a legacy path. A legacy path is returned as it is (it may name an entry
// that was written without being registered); a reference that names no asset gives an empty string.
juce::String logicalPathOf(const creation::assets::ProjectSession* session, const juce::String& referenceOrPath);

// A legacy path's reference, if the path is a registered asset; a doubled `asset:asset:<id>` loses its first prefix;
// otherwise the text unchanged.
juce::String upgradeImageReference(const creation::assets::ProjectSession* session, const juce::String& referenceOrPath);

// A short human name for a reference, for messages: the asset's display name, else the text.
juce::String describe(const creation::assets::ProjectSession* session, const juce::String& referenceOrPath);
}
