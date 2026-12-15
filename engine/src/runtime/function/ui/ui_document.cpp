// do@Redlive

#include "ui_document.h"

#include "runtime/core/object/object.h"
#include "runtime/core/utils/common.h"
#include "runtime/resource/asset/types/ui_document_asset.h"

namespace dodoe {

    namespace {

        UnorderedMap<InstanceID, Scope<UIDocument>> s_ui_document_cache{};

    }

    UIDocument* UIDocument::Create(const ObjectID& id, const UIDocumentAsset& asset) {
        if (id.local_id != 0) {
            return nullptr;
        }
        if (const InstanceID existing = Object::FindInstanceID(id); existing != 0) {
            if (auto* obj = Object::FindObjectFromInstanceID(existing)) {
                return static_cast<UIDocument*>(obj);
            }
        }

        auto document = create_scope<UIDocument>(id);
        UIDocument* document_raw = document.get();
        document_raw->setName(asset.getName());
        document_raw->setDocument(asset.getDocument());
        s_ui_document_cache.emplace(document_raw->getInstanceID(), std::move(document));
        return document_raw;
    }

    void UIDocument::Shutdown() {
        s_ui_document_cache.clear();
    }

} // dodoe
