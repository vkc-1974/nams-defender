// File		:Config.h
// Author	:Victor Kovalevich
// Created	:Wed Nov 11 21:06:01 2020
#pragma once
#include "Defender/Common/ForkedLog.h"
#include "Defender/Tools/Tools.h"
#include <format>
#include <list>

namespace Defender {
namespace Tools {
namespace Impl {

//!
//! @ingroup xml_processing
//!
//! @brief Extract an XML tag attribute value
//!
//! @details This function template allows to extact an XML tag attribute value;
//!          throws an exception if cannot find specified attribute
//!          (e.g. improper XML tag/attribute name is passed)
//!
//! @see
//!          * @ref Defender::Tools::Impl::Configuration::Sections
//!          * @ref Defender::Tools::Impl::Configuration::Attributes
//!
//! @tparam Type The type which attribute value is cast to
//! @param[in] parentSection Parent XML tag (section)
//! @param[in] childNodeName Child XML tag (a child of `parentSection`)
//! @param[in] childAttrName Attribute name
//!
//! @return Extracted attribute's value
//!
template <class Type> const Type getAttrValue(const Defender::Tools::ConfigTree_t::value_type& parentSection,
                                              const std::string& childNodeName,
                                              const std::string& childAttrName) {
    Defender::Tools::ConfigTree_t::const_assoc_iterator pItem = parentSection.second.find(childNodeName);
    if (pItem == parentSection.second.not_found()) {
        auto error = std::format("Element [{}] is absent in [{}] section",
                                 childNodeName,
                                 parentSection.first);
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }
    std::string xpath = std::string("<xmlattr>.") + childAttrName;
    return pItem->second.get<Type>(xpath);
}

//!
//! @ingroup xml_processing
//!
//! @brief Extract an XML tag attribute value
//!
//! @details This function template allows to extact an XML tag attribute value;
//!          if specified attribute is missimg returns `defaultValue`
//!
//! @see
//!          * @ref Defender::Tools::Impl::Configuration::Sections
//!          * @ref Defender::Tools::Impl::Configuration::Attributes
//!
//! @tparam Type The type which attribute value is cast to
//! @param[in] parentSection Parent XML tag (section)
//! @param[in] childNodeName Child XML tag (a child of `parentSection`)
//! @param[in] childAttrName Attribute name
//! @param[in] defaultValue Attribute default value
//!
//! @return Extracted attribute's value or `defaultValue` if specified attribute
//!         is not available
//!
template <class Type> const Type getAttrValue(const Defender::Tools::ConfigTree_t::value_type& parentSection,
                                              const std::string& childNodeName,
                                              const std::string& childAttrName,
                                              const Type& defaultValue) {
    Defender::Tools::ConfigTree_t::const_assoc_iterator pItem = parentSection.second.find(childNodeName);
    if (pItem == parentSection.second.not_found()) {
        auto error = std::format("Element [{}] is absent in [{}] section",
                                 childNodeName,
                                 parentSection.first);
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }
    std::string xpath = std::string("<xmlattr>.") + childAttrName;
    return pItem->second.get<Type>(xpath, defaultValue);
}

//!
//! @ingroup xml_processing
//!
//! @brief Extract an XML tag attribute value
//!
//! @details This function template allows to extact an XML tag attribute value;
//!          throws an exception if cannot find specified attribute
//!          (e.g. improper XML tag/attribute name is passed)
//!
//! @see
//!          * @ref Defender::Tools::Impl::Configuration::Sections
//!          * @ref Defender::Tools::Impl::Configuration::Attributes
//!
//! @tparam Type The type which attribute value is cast to
//! @param[in] section XML tag (section) to be processed
//! @param[in] attrName Attribute name
//!
//! @return Extracted attribute's value
//!
template <class Type> const Type getAttrValue(const Defender::Tools::ConfigTree_t::value_type& section,
                                              const std::string& attrName) {
    std::string xpath = std::string("<xmlattr>.") + attrName;
    return section.second.get<Type>(xpath);
}

//!
//! @ingroup xml_processing
//!
//! @brief Extract an XML tag attribute value
//!
//! @details This function template allows to extact an XML tag attribute value;
//!          if specified attribute is missimg returns `defaultValue`
//!
//! @see
//!          * @ref Defender::Tools::Impl::Configuration::Sections
//!          * @ref Defender::Tools::Impl::Configuration::Attributes
//!
//! @tparam Type The type which attribute value is cast to
//! @param[in] section XML tag (section) to be processed
//! @param[in] attrName Attribute name
//! @param[in] defaultValue Attribute default value
//!
//! @return Extracted attribute's value or `defaultValue` if specified attribute
//!         is not available
//!
template <class Type> const Type getAttrValue2(const Defender::Tools::ConfigTree_t::value_type& section,
                                               const std::string& attrName,
                                               const Type& defaultValue) {
    std::string xpath = std::string("<xmlattr>.") + attrName;
    return section.second.get<Type>(xpath, defaultValue);
}

//!
//! @ingroup xml_processing
//!
//! @brief Extract an XML tag value
//!
//! @details This function template allows to extact an XML tag value;
//!          throws an exception if cannot find specified tag (section)
//!          (e.g. improper XML tag/attribute name is passed)
//!
//! @see
//!          * @ref Defender::Tools::Impl::Configuration::Sections
//!          * @ref Defender::Tools::Impl::Configuration::Attributes
//!
//! @tparam Type The type which attribute value is cast to
//! @param[in] parentSection Parent XML tag (section)
//! @param[in] childNodeName Child XML tag (a child of `parentSection`)
//!                          to be processed
//!
//! @return Extracted tag' value
//!
template <class Type> const Type getValue(const Defender::Tools::ConfigTree_t::value_type& parentSection,
                                          const std::string& childNodeName) {
    return parentSection.second.get<Type>(childNodeName);
}

//!
//! @ingroup xml_processing
//!
//! @brief Extract an XML tag value
//!
//! @details This function template allows to extact an XML tag value;
//!          if speciied tag is not available returns `dafaultValue`
//!
//! @see
//!          * @ref Defender::Tools::Impl::Configuration::Sections
//!          * @ref Defender::Tools::Impl::Configuration::Attributes
//!
//! @tparam Type The type which attribute value is cast to
//! @param[in] parentSection Parent XML tag (section)
//! @param[in] childNodeName Child XML tag (a child of `parentSection`)
//!                          to be processed
//! @param[in] defaultValue Tag default value
//!
//! @return Extracted tag' value
//!
template <class Type> const Type getValue(const Defender::Tools::ConfigTree_t::value_type& parentSection,
                                          const std::string& childNodeName,
                                          const Type& defaultValue) {
    return parentSection.second.get<Type>(childNodeName, defaultValue);
}

//!
//! @ingroup xml_processing
//!
//! @brief Convert a string into appropriate boolean value
//!
//! @details Boolean values in configuration file can be represent as
//!          following strings:
//!          - *TRUE:* "y", "true"
//!          - *FALSE:* "n", "false"
//!
//!          given function allows to translate a string from the list above
//!          into appropriate `boolean` value; if unsupported value is passed
//!          this function throws an exception;
//!
//! @see @ref Defender::Tools::Impl::Configuration::Values
//!
//! @param[in] value string value to be processed
//!
//! @return boolean value eqaul to passed string
//!
bool strToBool(const std::string& value);

namespace Configuration {

//!
//! @ingroup xml_processing
//!
//! @brief Collection of allowed XML tags
//!
//! @details This class is intended to collect string constant with XML
//!          tags allowed in configuration files;
//!
class Sections {
public:
    static constexpr std::string_view Logger = "logger";
    static constexpr std::string_view SIPProcessor = "sip-processor";
    static constexpr std::string_view DBConnection = "db-connection";
    static constexpr std::string_view Listener = "listener";
};

//!
//! @ingroup xml_processing
//!
//! @brief Collection of allowed XML tags
//!
//! @details This class is intended to collect string constant with XML
//!          attributes allowed in configuration files;
//!
class Attributes {
public:
    static constexpr std::string_view Type = "type";
    static constexpr std::string_view Truncate = "truncate";
    static constexpr std::string_view Priority = "priority";
    static constexpr std::string_view Clock = "clock";
    static constexpr std::string_view LocalTime = "local_time";
    static constexpr std::string_view ThreadId = "thread_id";
    static constexpr std::string_view Id = "id";
    static constexpr std::string_view ShMemSegmentName = "sh_mem_segment_name";
    static constexpr std::string_view MsgLength = "msg_length";
    static constexpr std::string_view QueueSize = "queue_size";
    static constexpr std::string_view FlushPeriod = "flush_period";
    static constexpr std::string_view StopSignal = "stop_signal";
    static constexpr std::string_view CPUAffinity = "cpu_afinity";
    static constexpr std::string_view CPUs = "cpus";
    static constexpr std::string_view Number = "number";
    static constexpr std::string_view IPv4 = "ipv4";
    static constexpr std::string_view Protocol = "protocol";
    static constexpr std::string_view Port = "port";
    static constexpr std::string_view BufferLength = "buffer_length";
    static constexpr std::string_view BufferPoolSize = "buffer_pool_size";
    static constexpr std::string_view Timeout = "timeout";
    static constexpr std::string_view SocketReadBufferSize = "read_buffer";
    static constexpr std::string_view IdlePeriod = "idle_period";
};

//!
//! @ingroup xml_processing
//!
//! @brief Collection of allowed boolean values in string format
//!
//! @details This class is intended to collect string constant used
//!          to represent boolean values in configuration files;
//!
class Values {
public:
    static constexpr std::string_view Yes = "y";
    static constexpr std::string_view No = "n";
    static constexpr std::string_view True = "true";
    static constexpr std::string_view False = "false";
};

}  // namespace Configuration

}  // namespace Impl
}  // namespace Tools
}  // namespace Defender
