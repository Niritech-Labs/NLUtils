#include "../../../include/NLUtils/NLGToolkit/Widgets.hpp"

using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;

void DrawCheckbox::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;
    if (!castedBasePtr->active) {
        if (castedBasePtr->nctx->style.checkbox.normal.type == NK_STYLE_ITEM_COLOR) {
            struct nk_style_item disabled = castedBasePtr->nctx->style.checkbox.normal;
            disabled.data.color = NewBrightness(disabled.data.color, DISABLED_FACTOR);

            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.checkbox.normal, disabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.checkbox.hover,  disabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.checkbox.active, disabled);
        }

        if (castedBasePtr->nctx->style.checkbox.cursor_normal.type == NK_STYLE_ITEM_COLOR) {
            struct nk_style_item cursorDisabled = castedBasePtr->nctx->style.checkbox.cursor_normal;
            cursorDisabled.data.color = NewBrightness(cursorDisabled.data.color, DISABLED_FACTOR);

            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.checkbox.cursor_normal, cursorDisabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.checkbox.cursor_hover,  cursorDisabled);
        }

        struct nk_color textDisabled = NewBrightness(castedBasePtr->nctx->style.checkbox.text_normal, DISABLED_FACTOR);
        struct nk_color borderDisabled = NewBrightness(castedBasePtr->nctx->style.checkbox.border_color, DISABLED_FACTOR);

        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.checkbox.border_color, borderDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.checkbox.text_normal,  textDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.checkbox.text_hover,   textDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.checkbox.text_active,  textDisabled);
    }

}
void DrawCheckbox::Body() {
    bool newstate = *castedBasePtr->state.get();
    nk_checkbox_label(castedBasePtr->nctx, castedBasePtr->text.c_str(), &newstate);
    if (castedBasePtr->active) *castedBasePtr->state = newstate;
}
void DrawCheckbox::End() {
    if (!castedBasePtr->active) {
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);

        if (castedBasePtr->nctx->style.checkbox.cursor_normal.type == NK_STYLE_ITEM_COLOR) {
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
        }

        if (castedBasePtr->nctx->style.checkbox.normal.type == NK_STYLE_ITEM_COLOR) {
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
        }
    }
}
void DrawCheckbox::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<Checkbox*>(base);
    basePtr = base;
}

WIDGET_SETUP_DEFAULT(Checkbox)
WIDGET_GET_DEFAULT(Checkbox)
