#pragma once
#include <unordered_map>
#include <string>
#include <memory>
#include <vector>
#include <functional>
#include <memory>

#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_STANDARD_BOOL
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_COMMAND_USERDATA
#include <Nuklear.h>

#include "../Logger.hpp"
#include "../Extra/Lang.hpp"
#include "Widgets/DrawCommands.hpp"
#include <glm/glm.hpp>
#include "../Flags.hpp"
#include <source_location>


#define NL_ANTICOPY(Class) //Class(const Class&) = delete;


#define WIDGET_SETUP_DEFAULT(Class)             \
void Class::Setup(struct nk_context* nctx) {    \
    drawCmds = std::make_shared<Draw##Class>(); \
    drawCmds.get()->Setup(this);                \
    this->nctx = nctx;                          \
}

#define WIDGET_GET_DEFAULT(Class)               \
std::shared_ptr<Widget> Class::Get() {          \
    return std::make_shared<Class>(*this);      \
}

namespace NLGT {

class AppWindow;

namespace Widgets {

class DrawStack;

struct StackContext {
    glm::vec2 winSize;
    std::shared_ptr<void> customData;
    NLLogger* Logger = nullptr;
    DrawStack* stack = nullptr;
};

class IDManager {
public:
    static uint64_t Acquire();
    static void Ref(uint64_t id);
    static void Unref(uint64_t id);
    
private:
    static NLLogger Logger;
    static uint64_t next;
    static std::vector<uint64_t> free;
    static std::unordered_map<uint64_t,uint32_t> refs;
};


class DrawStack;
class Widget;

class DrawStack {
public:
    NL_LOGGER_METHODS(Logger) 
    void Setup(struct nk_context* nctx,NLGT::AppWindow* win);
    void Add(Widget& widget);
    void Delete(Widget& widget);
    void Delete(uint64_t widget);
    void Draw();
    void SetCustomData(std::shared_ptr<void> data);
    template <typename Wgti>
    std::shared_ptr<Wgti> GetWidget(uint64_t id);
    template <typename Wgt>
    std::shared_ptr<Wgt> GetWidget(Widget& widget);

private:
    NLGT::AppWindow* win;
    StackContext ctx;
    NLLogger Logger;
    DrawCommands::DrawCommand drawCmds;
    struct nk_context* nctx = nullptr;
    std::unordered_map<uint64_t,std::shared_ptr<Widget>> Widgets;
};

enum IDType {
    ID,
    ParentID
};

class Widget {
public:
    Widget(NLGT_DEBUG_ARG) {
        id = IDManager::Acquire();
        NLGT_DEBUG_ACTION_WIDGET
    }
    Widget(uint64_t id,IDType typ NLGT_DEBUG_ARGM) {
        if (typ == IDType::ID) {
            this->id = id;
            IDManager::Ref(id);
            __setupMeta.idReferenced = true;
        }
        else if (typ == IDType::ParentID) {
            this->parentid = id;
            this->id = IDManager::Acquire();
            __setupMeta.idAcicured = true;
        }
        NLGT_DEBUG_ACTION_WIDGET
    }
    Widget(Widget& parent,IDType typ NLGT_DEBUG_ARGM) {
        if (typ == IDType::ID) {
            this->parentid = parent.id;
            this->id = IDManager::Acquire();
            __setupMeta.idAcicured = true;
        }
        else if (typ == IDType::ParentID) {
            this->parentid = parent.parentid;
            this->id = IDManager::Acquire();
            __setupMeta.idAcicured = true;
        }
        NLGT_DEBUG_ACTION_WIDGET
    }
    Widget(Widget& parent, uint64_t id NLGT_DEBUG_ARGM) {
        this->id = id;
        parentid = parent.id;
        IDManager::Ref(id);
        __setupMeta.idReferenced = true;
        NLGT_DEBUG_ACTION_WIDGET
    }
    Widget(uint64_t parentid, uint64_t id NLGT_DEBUG_ARGM) {
        this->id = id;
        this->parentid = parentid;
        IDManager::Ref(id);
        __setupMeta.idReferenced = true;
        NLGT_DEBUG_ACTION_WIDGET
    }
    Widget(const Widget& other) {
        id = other.id;
        parentid = other.parentid;
        
        onUpdate = other.onUpdate;
        onDelete = other.onDelete;
        onSetup = other.onSetup;

        __toDelete = false;
        IDManager::Ref(id);
        __setupMeta.idReferenced = true;
    }
    ~Widget() {
        IDManager::Unref(id);
    }

    uint64_t id;
    uint64_t parentid = UINT64_MAX;

    std::function<void(Widget*,StackContext*)> onUpdate;
    std::function<void(Widget*,StackContext*)> onSetup;
    std::function<void(Widget*,StackContext*)> onDelete;

    std::shared_ptr<DrawCommands::DrawCommand> drawCmds;

    struct nk_context* nctx = nullptr;

    virtual void Setup(struct nk_context* nctx) {
        drawCmds = std::make_shared<DrawCommands::DrawCommand>();
        drawCmds.get()->Setup(this);
        this->nctx = nctx;
    }

    virtual std::shared_ptr<Widget> Get() {
        return std::make_shared<Widget>(*this);
    }

    NLGT_DEBUG_FIELD
    bool __toDelete = false;

    struct WidgetSetupMeta {
        bool idAcicured = false;
        bool idReferenced = false;
    } __setupMeta;
};


template <typename Wgti>
std::shared_ptr<Wgti> DrawStack::GetWidget(uint64_t id) {
    auto it = this->Widgets.find(id);
    if (it != Widgets.end()) {
        std::shared_ptr<Wgti> dc = std::dynamic_pointer_cast<Wgti>(it->second);
        if (dc) {
            return dc;
        }
        else {
            Logger.Warning("different Widget ["+std::to_string(id)+"] type");
            return nullptr;
        }
    }
    else {
        Logger.Warning("Widget ["+std::to_string(id)+"] is not found");
        return nullptr;
    }
}
template <typename Wgt>
std::shared_ptr<Wgt> DrawStack::GetWidget(Widget& widget) {
    auto it = this->Widgets.find(widget.id);
    if (it != Widgets.end()) {
        std::shared_ptr<Wgt> dc = std::dynamic_pointer_cast<Wgt>(it->second);
        if (dc) {
            return dc;
        }
        else {
            Logger.Warning("different Widget ["+std::to_string(widget.id)+"] type");
            return nullptr;
        }
    }
    else {
        Logger.Warning("Widget ["+std::to_string(widget.id)+"] is not found");
        return nullptr;
    }
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///WIDGETS
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//////////////////////////////// Windods /////////////////////////////////////////////////
/// Window 
class Window : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Window)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;
    std::string name;
    nk_flags flags = 0;
    struct nk_rect position;
};

//////////////////////////////// Layouts /////////////////////////////////////////////////
/// Layout
class Layout : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Layout)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;
    //type of layout
    enum class Type : int {
        GRID,
        SPACE,
        HBox,
        VBox
    } layoutType = Type::HBox;
    //space
    void SetPosition(Widget& positionedWidget,struct nk_rect pos);
    //row dynamic
    void SetPosition(Widget& positionedWidget,int order);
    //row static
    void SetPosition(Widget& positionedWidget,float width,int order);
    //grid
    void SetPosition(Widget& positionedWidget,glm::vec2 pos);

    //space
    void SetPosition(uint64_t positionedWidget,struct nk_rect pos);
    //row dynamic
    void SetPosition(uint64_t positionedWidget,int order);
    //row static
    void SetPosition(uint64_t positionedWidget,float width,int order);
    //grid
    void SetPosition(uint64_t positionedWidget,glm::vec2 pos);

    bool UnsetPosition(Widget& positionedWidget);
    bool UnsetPosition(uint64_t positionedWidget);
    void UnsetPositionAll();

    //internal data
    std::unordered_map<uint64_t,glm::mat3x4> positions;
    //height of layout
    float height = 40;
    //Either NK_DYNAMIC for window ratio or NK_STATIC for fixed size columns (only space)
    nk_layout_format posFormat;
};

/// TreeSubLayout
class TreeSubLayout : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(TreeSubLayout)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    struct nk_image image = nk_image_id(0);

    nk_tree_type type = NK_TREE_TAB;
    nk_collapse_states state = NK_MINIMIZED;
    
    std::string name = "";

    void SetPosition(Widget& positionedWidget,int order);
    void SetPosition(uint64_t positionedWidget,int order);

    bool UnsetPosition(Widget& positionedWidget);
    bool UnsetPosition(uint64_t positionedWidget);
    void UnsetPositionAll();

    std::unordered_map<uint64_t,int> positions;
};

/// GroupSubLayout 
class GroupSubLayout : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(GroupSubLayout)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;
    std::string name = "";
    nk_flags flags = 0;

    void SetPosition(Widget& positionedWidget,int order);
    void SetPosition(uint64_t positionedWidget,int order);

    bool UnsetPosition(Widget& positionedWidget);
    bool UnsetPosition(uint64_t positionedWidget);
    void UnsetPositionAll();

    std::unordered_map<uint64_t,int> positions;
};



//////////////////////////////// Elements /////////////////////////////////////////////////
/// Custom 
class Custom : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Custom)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    std::shared_ptr<void> data;
    std::function<void(struct nk_context*,std::shared_ptr<void>)> functional;
};

/// Button 
struct RadioGroup {
    std::unordered_map<uint64_t,bool> states;

    void SetActive(uint64_t button) {
        for (auto& [id, active] : states) {
            active = false;
        }
        states[button] = true;
    }

    bool GetState(uint64_t button) {
        auto it = states.find(button);
        if (it != states.end()) return it->second;
        return false;
    }

    uint64_t GetActive() {
        for (auto& [id, active] : states) {
            if (active) return id;
        }
        return UINT64_MAX;
    }
};
class Button : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Button)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    enum class Type : int {
        RADIO,
        BASE,
        SYMBOL
    } buttonType = Type::BASE;

    
    //RADIO
    std::shared_ptr<RadioGroup> group;

    //SYMBOL
    nk_symbol_type symbolType = NK_SYMBOL_NONE;

    //BASE
    struct nk_image img = nk_image_id(0);
    //BASE
    bool active = true;
    //BASE
    std::string text = "";
    //BASE
    nk_text_align alignment = NK_TEXT_ALIGN_CENTERED;
    //BASE
    bool toggleMode = false;
    //If Toggle mode 
    bool toggleState = false;

    std::function<void(glm::vec2)> RightClick;
    std::function<void(glm::vec2,bool)> LeftClick;
};

/// Label 
class Label : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Label)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;


    enum class Type : int {
        BASE,
        COLORED
    } labelType = Type::BASE;

    std::string text = "";
    nk_flags alignment = NK_TEXT_CENTERED;
    bool autowrap = false;
    nk_color color = nk_rgb(0,0,0);
};

/// Text 
class Text : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Text)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    enum class Type : int {
        BASE,
        COLORED
    } textType = Type::BASE;

    std::string text = "";
    int length = 0;
    nk_text_align alignment = NK_TEXT_ALIGN_CENTERED;
    bool autowrap = false;
    nk_color color = nk_rgb(50,50,50);
};

/// Image 
class Image : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Image)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    struct nk_image image = nk_image_id(0);
};

/// Value 
class Value : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Value)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    enum class Type : int {
        BOOL,
        INT,
        FLOAT
    } valueType = Type::INT;

    std::string text = ""; 
    int intValue = 0;
    bool boolValue = 0;
    float floatValue = 0;

};

/// Checkbox
class Checkbox : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Checkbox)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    std::string text = ""; 
    bool active = true;
    std::shared_ptr<bool> state = std::make_shared<bool>();;
};

/// Entry 
class Entry : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Entry)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    int lenth = 512;
    std::shared_ptr<std::string> text = std::make_shared<std::string>();

    nk_plugin_filter filter = nk_filter_default;
    nk_flags editFlags = 0;
    bool active = true;

    std::function<void(Entry*)> Active;
    std::function<void(Entry*)> Deactivated;
    std::function<void(Entry*)> Commited;
};

/// Slider
class Slider : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Slider)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    enum class Type : int {
        INT,
        FLOAT
    } sliderType = Type::FLOAT;

    bool active = true;

    float valPerStep = 1;
    float maxValue = 100;
    float minValue = 0;

    std::shared_ptr<int> intValue = std::make_shared<int>();
    std::shared_ptr<float> floatValue = std::make_shared<float>();

};

/// Progress
class Progress : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Progress)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    bool modifyable = false;
    bool active = true;
    float maxValue = 100;
    std::shared_ptr<float> currentValue = std::make_shared<float>();

};

/// Property 
class Property : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Property)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    enum class Type : int {
        INT,
        FLOAT
    } propertyType = Type::FLOAT;

    float valPerStep = 1;
    float incPerPixel = 2;
    float maxValue = 100;
    float minValue = 0;

    std::string text = ""; 
    bool active = true;
    std::shared_ptr<int> intProperty = std::make_shared<int>();
    std::shared_ptr<float> floatProperty = std::make_shared<float>();
};


//ListWiew

//Menubar

//Combobox
class Combobox : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Combobox)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    int currentElement = 0;
    std::vector<std::string> options;
    float optionsHeight = 20;
    bool active = true;
    glm::vec2 size = glm::vec2(40);
};



//Knob
class Knob : public Widget {
public:
    using Widget::Widget;
    NL_ANTICOPY(Knob)
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    enum class Type : int {
        INT,
        FLOAT
    } knobType = Type::FLOAT;

    float step = 1;
    float maxValue = 100;
    float minValue = 0;
    float deadZone_degrees = 45;
    bool active = true;
    nk_heading heading = NK_DOWN;

    std::shared_ptr<int> intKnob  = std::make_shared<int>();
    std::shared_ptr<float> floatKnob = std::make_shared<float>();
};


//ColorPicker
class ColorPicker : public Widget {
public:
    using Widget::Widget;
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;
    nk_colorf color = {0,0,0,0};
    nk_color_format format = NK_RGBA;
};

//AbstractParamList
class AbstractParamList : public Widget {
public:
    using Widget::Widget;
    void Setup(struct nk_context* nctx) override;
    std::shared_ptr<Widget> Get() override;

    bool dynamic = true;
    bool hideNames = false;

    constructed reference = NLEL::make_constructed<Property>(id,IDType::ParentID);

    glm::vec2 size = glm::vec2(-1,-1);

    uint16_t maxElements = UINT16_MAX;
    uint16_t minElements = 0;

    float paramHeight = 30;

    uint64_t AddParam(std::string name);
    bool SetParamName(uint64_t id,std::string newName);
    bool DelParam(uint64_t id);
    void ClearParams();

    std::vector<uint64_t> __toDeleteIW__;
    std::unordered_map<uint64_t,std::pair<std::string,std::shared_ptr<Widget>>> params;
};

}

#define DISABLED_FACTOR 0.8

static struct nk_color NewBrightness(struct nk_color c, float factor) {
    return nk_rgba((nk_byte)(c.r * factor),(nk_byte)(c.g * factor),(nk_byte)(c.b * factor),c.a);
}

}


