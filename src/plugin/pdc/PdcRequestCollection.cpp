#include "PdcRequest.h"
#include "PdcRequestCollection.h"

namespace UKControllerPlugin::Pdc {
    void PdcRequestCollection::Add(const std::shared_ptr<PdcRequest>& request)
    {
        auto lock = this->Lock();
        this->requests[request->Id()] = request;
    }

    auto PdcRequestCollection::Get(const std::string& callsign) const -> std::shared_ptr<PdcRequest>
    {
        auto lock = this->Lock();
        for (const auto& [id, request] : this->requests) {
            if (request->Callsign() == callsign) {
                return request;
            }
        }

        return nullptr;
    }

    auto PdcRequestCollection::Count() const -> size_t
    {
        auto lock = this->Lock();
        return this->requests.size();
    }

    void PdcRequestCollection::Remove(int id)
    {
        auto lock = this->Lock();
        this->requests.erase(id);
    }

    void PdcRequestCollection::Clear()
    {
        auto lock = this->Lock();
        this->requests.clear();
    }

    auto PdcRequestCollection::Lock() const -> std::lock_guard<std::mutex>
    {
        return std::lock_guard(this->collectionLock);
    }
} // namespace UKControllerPlugin::Pdc
