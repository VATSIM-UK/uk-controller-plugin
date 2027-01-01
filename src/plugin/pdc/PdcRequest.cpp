#include "PdcRequest.h"

namespace UKControllerPlugin::Pdc {
    PdcRequest::PdcRequest(
        int id, std::string callsign, std::string airfield, std::string status, std::string requestText)
        : id(id), callsign(std::move(callsign)), airfield(std::move(airfield)), status(std::move(status)),
          requestText(std::move(requestText))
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

    auto PdcRequest::RequestText() const -> const std::string&
    {
        return this->requestText;
    }
} // namespace UKControllerPlugin::Pdc
