#include "../../../include/NLUtils/NLGToolkit/Widgets.hpp"

using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;

void DrawEntry::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;

    if (!castedBasePtr->active) {
    if (castedBasePtr->nctx->style.edit.normal.type == NK_STYLE_ITEM_COLOR) {
        struct nk_style_item disabled = castedBasePtr->nctx->style.edit.normal;
        disabled.data.color = NewBrightness(disabled.data.color, DISABLED_FACTOR);

        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.normal, disabled);
        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.hover, disabled);
        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.active, disabled);
    }

    struct nk_color borderDisabled = NewBrightness(castedBasePtr->nctx->style.edit.border_color, DISABLED_FACTOR);
    struct nk_color textDisabled = NewBrightness(castedBasePtr->nctx->style.edit.text_normal, DISABLED_FACTOR);
    struct nk_color cursorHidden = nk_rgba(0, 0, 0, 0);

    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.border_color, borderDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.text_normal, textDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.text_hover, textDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.text_active, textDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.cursor_normal, cursorHidden);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.cursor_hover, cursorHidden);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.cursor_text_normal, textDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.edit.cursor_text_hover, textDisabled);
    }

}
void DrawEntry::Body() {
    if ((int)castedBasePtr->text->size() < castedBasePtr->lenth) {
        castedBasePtr->text->resize(castedBasePtr->lenth);
    }

    if (castedBasePtr->active) {
        nk_flags result = nk_edit_string_zero_terminated(castedBasePtr->nctx, castedBasePtr->editFlags, castedBasePtr->text->data(), castedBasePtr->lenth, castedBasePtr->filter);

        if ((result & NK_EDIT_ACTIVATED) && castedBasePtr->Active) castedBasePtr->Active(castedBasePtr);
        if ((result & NK_EDIT_DEACTIVATED) && castedBasePtr->Deactivated) castedBasePtr->Deactivated(castedBasePtr);
        if ((result & NK_EDIT_COMMITED) && castedBasePtr->Commited) castedBasePtr->Commited(castedBasePtr);
    }
    else {
        nk_edit_string_zero_terminated(castedBasePtr->nctx, NK_EDIT_READ_ONLY, castedBasePtr->text->data(), castedBasePtr->lenth, castedBasePtr->filter);
    }
}
void DrawEntry::End() {
    if (!castedBasePtr->active) {
    nk_style_pop_color(castedBasePtr->nctx);
    nk_style_pop_color(castedBasePtr->nctx);
    nk_style_pop_color(castedBasePtr->nctx);
    nk_style_pop_color(castedBasePtr->nctx);
    nk_style_pop_color(castedBasePtr->nctx);
    nk_style_pop_color(castedBasePtr->nctx);
    nk_style_pop_color(castedBasePtr->nctx);
    nk_style_pop_color(castedBasePtr->nctx);

    if (castedBasePtr->nctx->style.edit.normal.type == NK_STYLE_ITEM_COLOR) {
        nk_style_pop_style_item(castedBasePtr->nctx);
        nk_style_pop_style_item(castedBasePtr->nctx);
        nk_style_pop_style_item(castedBasePtr->nctx);
    }
    }
}
void DrawEntry::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<Entry*>(base);
    basePtr = base;
}

WIDGET_SETUP_DEFAULT(Entry)
WIDGET_GET_DEFAULT(Entry)