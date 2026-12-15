#include "../../../include/NLUtils/NLGToolkit/Widgets.hpp"

using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;
int nl_combo(struct nk_context *ctx, std::vector<std::string>& options, int count, int selected, int options_height, struct nk_vec2 size,bool enabled);

void DrawCombobox::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;
    if (!castedBasePtr->active) {
        if (castedBasePtr->nctx->style.combo.normal.type == NK_STYLE_ITEM_COLOR) {
            struct nk_style_item disabled = castedBasePtr->nctx->style.combo.normal;
            disabled.data.color = NewBrightness(disabled.data.color, DISABLED_FACTOR);

            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.normal, disabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.hover,  disabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.active, disabled);
        }

        if (castedBasePtr->nctx->style.combo.button.normal.type == NK_STYLE_ITEM_COLOR) {
            struct nk_style_item btnDisabled = castedBasePtr->nctx->style.combo.button.normal;
            btnDisabled.data.color = NewBrightness(btnDisabled.data.color, DISABLED_FACTOR);

            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.button.normal, btnDisabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.button.hover,  btnDisabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.button.active, btnDisabled);
        }

        struct nk_color textDisabled = NewBrightness(castedBasePtr->nctx->style.combo.label_normal, DISABLED_FACTOR);
        struct nk_color borderDisabled = NewBrightness(castedBasePtr->nctx->style.combo.border_color, DISABLED_FACTOR);
        struct nk_color symDisabled = NewBrightness(castedBasePtr->nctx->style.combo.symbol_normal, DISABLED_FACTOR);
        struct nk_color btnTextDisabled = NewBrightness(castedBasePtr->nctx->style.combo.button.text_normal, DISABLED_FACTOR);

        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.border_color, borderDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.label_normal, textDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.label_hover,  textDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.label_active, textDisabled);

        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.symbol_normal, symDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.symbol_hover,  symDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.symbol_active, symDisabled);

        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.button.text_normal, btnTextDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.button.text_hover,  btnTextDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.combo.button.text_active, btnTextDisabled);
    }

}
void DrawCombobox::Body() {
    castedBasePtr->currentElement = nl_combo(
        castedBasePtr->nctx, 
        castedBasePtr->options, 
        castedBasePtr->options.size(),
        castedBasePtr->currentElement,castedBasePtr->optionsHeight,
        nk_vec2(castedBasePtr->size.x,castedBasePtr->size.y),castedBasePtr->active
    );
}
void DrawCombobox::End() {
    if (!castedBasePtr->active) {
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);

        if (castedBasePtr->nctx->style.combo.button.normal.type == NK_STYLE_ITEM_COLOR) {
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
        }

        if (castedBasePtr->nctx->style.combo.normal.type == NK_STYLE_ITEM_COLOR) {
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
        }
    }
}
void DrawCombobox::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<Combobox*>(base);
    basePtr = base;
}

WIDGET_SETUP_DEFAULT(Combobox)
WIDGET_GET_DEFAULT(Combobox)

struct nk_vec2 getPadding(const struct nk_style *style, enum nk_panel_type type) {
    switch (type) {
        default:
        case NK_PANEL_WINDOW: return style->window.padding;
        case NK_PANEL_GROUP: return style->window.group_padding;
        case NK_PANEL_POPUP: return style->window.popup_padding;
        case NK_PANEL_CONTEXTUAL: return style->window.contextual_padding;
        case NK_PANEL_COMBO: return style->window.combo_padding;
        case NK_PANEL_MENU: return style->window.menu_padding;
        case NK_PANEL_TOOLTIP: return style->window.menu_padding;
    }
}


int nl_combo(struct nk_context *ctx, std::vector<std::string>& options, int count, int selected, int options_height, struct nk_vec2 size,bool enabled) {
    int i = 0;
    int maxHeight;
    struct nk_vec2 itemSpacing;
    struct nk_vec2 windowPadding;

    if (!ctx || options.empty() ||!count) return selected;

    itemSpacing = ctx->style.window.spacing;
    windowPadding = getPadding(&ctx->style, ctx->current->layout->type);
    maxHeight = count * options_height + count * (int)itemSpacing.y;
    maxHeight += (int)itemSpacing.y * 2 + (int)windowPadding.y * 2;
    size.y = NK_MIN(size.y, (float)maxHeight);
    if (nk_combo_begin_label(ctx, options[selected].c_str(), size)) {
        if (enabled) {
            nk_layout_row_dynamic(ctx, (float)options_height, 1);
            for (i = 0; i < count; ++i) {
                if (nk_combo_item_label(ctx, options[i].c_str(), NK_TEXT_LEFT)) selected = i;
            }
        }
        nk_combo_end(ctx);
    }
    return selected;
}