#include "PdcRequest.h"

namespace UKControllerPlugin::Pdc {
    PdcRequest::PdcRequest(int id, std::string callsign, std::string airfield, std::string status)
        : id(id), callsign(std::move(callsign)), airfield(std::move(airfield)), status(std::move(status))
    {
    }

    auto PdcRequest::Id() const -> int
    {
        return this->id;
    }

    auto PdcRequest::Callsign() const -> const std::string&
    {
        return this->callsign;
    }

    auto PdcRequest::Airfield() const -> const std::string&
    {
        return this->airfield;
    }

    auto PdcRequest::Status() const -> const std::string&
    {
        return this->status;
    }
} // namespace UKControllerPlugin::Pdc
