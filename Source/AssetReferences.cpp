#include "AssetReferences.h"

#include <cstring>

namespace asset_refs
{
bool isReference(const juce::String& text)
{
    return text.startsWith(prefix);
}

juce::String make(const creation::assets::AssetDescriptor& asset)
{
    return juce::String(prefix) + juce::String(asset.id);
}

const creation::assets::AssetDescriptor* find(const creation::assets::ProjectSession* session, const juce::String& referenceOrPath)
{
    if (session == nullptr || ! session->isValid() || referenceOrPath.isEmpty())
        return nullptr;
    const auto& catalog = session->getManifest().assetCatalog;
    if (isReference(referenceOrPath))
    {
        const auto id = referenceOrPath.substring(static_cast<int>(std::strlen(prefix))).trim();
        if (id.isEmpty())
            return nullptr;
        if (const auto* byVersion = catalog.findByVersionId(id))
            return byVersion;
        return catalog.findById(id);
    }
    for (const auto& asset : catalog.assets)
        if (asset.logicalPath == referenceOrPath)
            return &asset;
    return nullptr;
}

juce::String logicalPathOf(const creation::assets::ProjectSession* session, const juce::String& referenceOrPath)
{
    if (! isReference(referenceOrPath))
        return referenceOrPath;
    const auto* asset = find(session, referenceOrPath);
    return asset != nullptr ? juce::String(asset->logicalPath) : juce::String();
}

juce::String upgradeImageReference(const creation::assets::ProjectSession* session, const juce::String& referenceOrPath)
{
    if (referenceOrPath.isEmpty() || isReference(referenceOrPath))
        return referenceOrPath;
    const auto* asset = find(session, referenceOrPath);
    return asset != nullptr ? make(*asset) : referenceOrPath;
}

juce::String describe(const creation::assets::ProjectSession* session, const juce::String& referenceOrPath)
{
    if (const auto* asset = find(session, referenceOrPath); asset != nullptr && asset->displayName.isNotEmpty())
        return asset->displayName;
    return referenceOrPath;
}
}
