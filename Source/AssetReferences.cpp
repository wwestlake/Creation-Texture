#include "AssetReferences.h"

#include <cstring>

namespace asset_refs
{
bool isReference(const juce::String& text)
{
    return text.startsWith(prefix);
}

bool isDoublePrefixed(const juce::String& text)
{
    return text.startsWith(juce::String(prefix) + prefix);
}

juce::String make(const creation::assets::AssetDescriptor& asset)
{
    // Suite catalog ids already start with "asset:"; such an id is its own reference and is never prefixed again.
    const juce::String id(asset.id);
    return id.startsWith(prefix) ? id : juce::String(prefix) + id;
}

const creation::assets::AssetDescriptor* find(const creation::assets::ProjectSession* session, const juce::String& referenceOrPath)
{
    if (session == nullptr || ! session->isValid() || referenceOrPath.isEmpty())
        return nullptr;
    const auto& catalog = session->getManifest().assetCatalog;
    if (isReference(referenceOrPath))
    {
        // The reference as the catalog keeps it (an id carrying "asset:"), else the text after one prefix. A doubled
        // prefix names nothing; upgradeImageReference rewrites the ones saved before the single-prefix rule.
        if (isDoublePrefixed(referenceOrPath))
            return nullptr;
        const auto stripped = referenceOrPath.substring(static_cast<int>(std::strlen(prefix))).trim();
        if (stripped.isEmpty())
            return nullptr;
        for (const auto& id : { referenceOrPath.trim(), stripped })
        {
            if (const auto* byVersion = catalog.findByVersionId(id))
                return byVersion;
            if (const auto* byId = catalog.findById(id))
                return byId;
        }
        return nullptr;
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
    if (isDoublePrefixed(referenceOrPath))
        return referenceOrPath.substring(static_cast<int>(std::strlen(prefix)));   // asset:asset:<hex> -> asset:<hex>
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
