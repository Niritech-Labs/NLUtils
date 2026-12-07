#pragma once

#define NL_DEBUG
#ifdef NL_DEBUG
#include <source_location>
#define NL_LOGGER_PRODUCTION false

//Widgets
#define NLGT_DEBUG_FIELD std::source_location __loc;
#define NLGT_DEBUG_ARG std::source_location l = std::source_location::current()
#define NLGT_DEBUG_ARGM ,std::source_location l = std::source_location::current()
#define NLGT_DEBUG_ACTION_WIDGET __loc = l; 
#define NLGT_DEBUG_ACTION_STACK(widget) ([](auto&& widget) {if constexpr (std::is_pointer_v<std::decay_t<decltype(widget)>>) \
    return "Ln:" + std::to_string((widget)->__loc.line()) + ",Fl:" + std::string((widget)->__loc.file_name()); \
    else return "Ln:" + std::to_string((widget).__loc.line()) + ",Fl:" + std::string((widget).__loc.file_name());\
}(widget))



#else
#define NL_LOGGER_PRODUCTION true

//Widgets
#define NLGT_DEBUG_FIELD 
#define NLGT_DEBUG_ARG
#define NLGT_DEBUG_ARGM
#define NLGT_DEBUG_ACTION_WIDGET
#define NLGT_DEBUG_ACTION_STACK(widget) ""

#endif 