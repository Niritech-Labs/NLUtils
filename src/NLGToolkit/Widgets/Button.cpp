#include "../../../include/NLUtils/NLGToolkit/Widgets.hpp"
#include <map>

using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;


void DrawButton::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;
    if (!castedBasePtr->active) {
        struct nk_color disabledBorder;
        struct nk_color disabledText;
        struct nk_style_item disabled;

        switch (castedBasePtr->buttonType) {
        case Button::Type::BASE:
        case Button::Type::SYMBOL:
            if (castedBasePtr->nctx->style.button.normal.type == NK_STYLE_ITEM_COLOR) {
                disabled = castedBasePtr->nctx->style.button.normal;
                disabled.data.color = NewBrightness(disabled.data.color, DISABLED_FACTOR);

                nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.button.normal, disabled);
                nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.button.hover,  disabled);
                nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.button.active, disabled);
            }

            disabledText = NewBrightness(castedBasePtr->nctx->style.button.text_normal, DISABLED_FACTOR);
            disabledBorder = NewBrightness(castedBasePtr->nctx->style.button.border_color, DISABLED_FACTOR);

            nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.button.border_color, disabledBorder);
            nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.button.text_normal, disabledText);
            nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.button.text_hover,  disabledText);
            nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.button.text_active, disabledText);
            break;

        case Button::Type::RADIO:
            if (castedBasePtr->nctx->style.option.normal.type == NK_STYLE_ITEM_COLOR) {
                disabled = castedBasePtr->nctx->style.option.normal;
                disabled.data.color = NewBrightness(disabled.data.color, DISABLED_FACTOR);
                nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.option.normal, disabled);
                nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.option.hover,  disabled);
                nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.option.active, disabled);
            }
            if (castedBasePtr->nctx->style.option.cursor_normal.type == NK_STYLE_ITEM_COLOR) {
                struct nk_style_item cursorDisabled = castedBasePtr->nctx->style.option.cursor_normal;
                cursorDisabled.data.color = NewBrightness(cursorDisabled.data.color, DISABLED_FACTOR);
                nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.option.cursor_normal, cursorDisabled);
                nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.option.cursor_hover,  cursorDisabled);
            }

            disabledText = NewBrightness(castedBasePtr->nctx->style.option.text_normal, DISABLED_FACTOR);
            disabledBorder = NewBrightness(castedBasePtr->nctx->style.option.border_color, DISABLED_FACTOR);

            nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.option.border_color, disabledBorder);
            nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.option.text_normal,  disabledText);
            nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.option.text_hover,   disabledText);
            nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.option.text_active,  disabledText);
        }
    }
}
void DrawButton::Body() {
    struct nk_rect bounds = nk_widget_bounds(castedBasePtr->nctx);
    glm::vec2 pos(bounds.x, bounds.y);

    bool clicked = false;

    switch (castedBasePtr->buttonType) {
        case Button::Type::RADIO:
            clicked = nk_option_label(castedBasePtr->nctx, castedBasePtr->text.c_str(), castedBasePtr->toggleState);
            break;

        case Button::Type::SYMBOL:
            clicked = nk_button_symbol(castedBasePtr->nctx, castedBasePtr->symbolType);
            break;

        case Button::Type::BASE:
            if (castedBasePtr->img.handle.id != 0 && !castedBasePtr->text.empty()) {
                clicked = nk_button_image_text(castedBasePtr->nctx, castedBasePtr->img, castedBasePtr->text.c_str(),(int)castedBasePtr->text.size(), castedBasePtr->alignment);
            }
            else if (castedBasePtr->img.handle.id != 0) {
                clicked = nk_button_image(castedBasePtr->nctx, castedBasePtr->img);
            }
            else {
                clicked = nk_button_label(castedBasePtr->nctx, castedBasePtr->text.c_str());
            }
            break;
        default:
            break;
    }

    if (!castedBasePtr->active) clicked = false;

    

    if (clicked) {
        if (castedBasePtr->group && castedBasePtr->buttonType == Button::Type::RADIO) {
            castedBasePtr->group->SetActive(castedBasePtr->id);
            castedBasePtr->toggleState = castedBasePtr->group->GetState(castedBasePtr->id);
        }
        else if (castedBasePtr->buttonType == Button::Type::RADIO) {
            castedBasePtr->toggleState = !castedBasePtr->toggleState;
        }

        if (castedBasePtr->buttonType != Button::Type::RADIO || castedBasePtr->toggleMode == true) {
            castedBasePtr->toggleState = !castedBasePtr->toggleState;
        }

        if (castedBasePtr->LeftClick) castedBasePtr->LeftClick(pos,castedBasePtr->toggleState);
    }

    if (castedBasePtr->RightClick && nk_input_is_mouse_hovering_rect(&castedBasePtr->nctx->input, bounds) && nk_input_mouse_clicked(&castedBasePtr->nctx->input, NK_BUTTON_RIGHT, bounds)) {
        castedBasePtr->RightClick(pos);
    }
}
void DrawButton::End() {
    if (!castedBasePtr->active) {
        switch (castedBasePtr->buttonType) {
        case Button::Type::BASE:
        case Button::Type::SYMBOL:
            if (castedBasePtr->nctx->style.button.normal.type == NK_STYLE_ITEM_COLOR) {
                nk_style_pop_style_item(castedBasePtr->nctx);
                nk_style_pop_style_item(castedBasePtr->nctx);
                nk_style_pop_style_item(castedBasePtr->nctx);
            }

            nk_style_pop_color(castedBasePtr->nctx);
            nk_style_pop_color(castedBasePtr->nctx);
            nk_style_pop_color(castedBasePtr->nctx);
            nk_style_pop_color(castedBasePtr->nctx);
            break;

        case Button::Type::RADIO:
            if (castedBasePtr->nctx->style.option.normal.type == NK_STYLE_ITEM_COLOR) {
                nk_style_pop_style_item(castedBasePtr->nctx);
                nk_style_pop_style_item(castedBasePtr->nctx);
                nk_style_pop_style_item(castedBasePtr->nctx);
            }
            if (castedBasePtr->nctx->style.option.cursor_normal.type == NK_STYLE_ITEM_COLOR) {
                nk_style_pop_style_item(castedBasePtr->nctx);
                nk_style_pop_style_item(castedBasePtr->nctx);
            }

            nk_style_pop_color(castedBasePtr->nctx);
            nk_style_pop_color(castedBasePtr->nctx);
            nk_style_pop_color(castedBasePtr->nctx);
            nk_style_pop_color(castedBasePtr->nctx);
        }
    }
}
void DrawButton::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<Button*>(base);
    basePtr = base;
}

WIDGET_SETUP_DEFAULT(Button)
WIDGET_GET_DEFAULT(Button)