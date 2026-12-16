#pragma once

namespace UKControllerPlugin::Pdc {
    class PdcRequest;

    /*
     * All the open PDC requests, keyed by id.
     */
    class PdcRequestCollection
    {
        public:
        void Add(const std::shared_ptr<PdcRequest>& request);
        [[nodiscard]] auto Get(const std::string& callsign) const -> std::shared_ptr<PdcRequest>;
        [[nodiscard]] auto Count() const -> size_t;
        void Remove(int id);
        void Clear();

        private:
        [[nodiscard]] auto Lock() const -> std::lock_guard<std::mutex>;

        // Locks the collection for async access
        mutable std::mutex collectionLock;

        std::map<int, std::shared_ptr<PdcRequest>> requests;
    };
} // namespace UKControllerPlugin::Pdc
