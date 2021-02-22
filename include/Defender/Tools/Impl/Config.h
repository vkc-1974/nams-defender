// File		:Config.h
// Author	:Victor Kovalevich
// Created	:Wed Nov 11 21:06:01 2020
#pragma once
#include "Defender/Common/ForkedLog.h"
#include "Defender/Tools/Tools.h"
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
        std::ostringstream os;
        os << "Element ["
           << childNodeName
           << "] is absent in ["
           << parentSection.first
           << "] section";
        GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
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
        std::ostringstream os;
        os << "Element ["
           << childNodeName
           << "] is absent in ["
           << parentSection.first
           << "] section";
        GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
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
    static const char* Logger;
    static const char* SIPProcessor;
    static const char* DBConnection;
    static const char* Listener;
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
    static const char* Type;
    static const char* Truncate;
    static const char* Priority;
    static const char* Clock;
    static const char* LocalTime;
    static const char* ThreadId;
    static const char* Id;
    static const char* ShMemSegmentName;
    static const char* MsgLength;
    static const char* QueueSize;
    static const char* FlushPeriod;
    static const char* StopSignal;
    static const char* CPUAffinity;
    static const char* CPUs;
    static const char* Number;
    static const char* IPv4;
    static const char* Protocol;
    static const char* Port;
    static const char* BufferLength;
    static const char* BufferPoolSize;
    static const char* Timeout;
    static const char* SocketReadBufferSize;
    static const char* IdlePeriod;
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
    static const char* Yes;
    static const char* No;
    static const char* True;
    static const char* False;
};

}  // namespace Configuration

}  // namespace Impl
}  // namespace Tools
}  // namespace Defender
