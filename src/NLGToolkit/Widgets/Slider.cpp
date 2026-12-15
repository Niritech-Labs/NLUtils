#include "../../../include/NLUtils/NLGToolkit/Widgets.hpp"

using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;

void DrawSlider::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;
    if (!castedBasePtr->active) {
        if (castedBasePtr->nctx->style.slider.normal.type == NK_STYLE_ITEM_COLOR) {
            struct nk_style_item disabled = castedBasePtr->nctx->style.slider.normal;
            disabled.data.color = NewBrightness(disabled.data.color, DISABLED_FACTOR);

            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.normal, disabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.hover, disabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.active, disabled);
        }

        if (castedBasePtr->nctx->style.slider.cursor_normal.type == NK_STYLE_ITEM_COLOR) {
            struct nk_style_item cursorDisabled = castedBasePtr->nctx->style.slider.cursor_normal;
            cursorDisabled.data.color = NewBrightness(cursorDisabled.data.color, DISABLED_FACTOR);

            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.cursor_normal, cursorDisabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.cursor_hover, cursorDisabled);
            nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.cursor_active, cursorDisabled);
        }

        struct nk_color borderDisabled = NewBrightness(castedBasePtr->nctx->style.slider.border_color, DISABLED_FACTOR);
        struct nk_color barNormalDisabled = NewBrightness(castedBasePtr->nctx->style.slider.bar_normal, DISABLED_FACTOR);
        struct nk_color barFilledDisabled = NewBrightness(castedBasePtr->nctx->style.slider.bar_filled, DISABLED_FACTOR);

        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.border_color, borderDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.bar_normal, barNormalDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.bar_hover, barNormalDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.bar_active, barNormalDisabled);
        nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.slider.bar_filled, barFilledDisabled);
    }
}
void DrawSlider::Body() {
    switch (castedBasePtr->sliderType) {
        case Slider::Type::INT:
            if (castedBasePtr->active) nk_slider_int(castedBasePtr->nctx, (int)castedBasePtr->minValue, castedBasePtr->intValue.get(), (int)castedBasePtr->maxValue, (int)castedBasePtr->valPerStep);
            else {
                int value = *castedBasePtr->intValue.get();
                nk_slider_int(castedBasePtr->nctx, (int)castedBasePtr->minValue, &value, (int)castedBasePtr->maxValue, (int)castedBasePtr->valPerStep);
            }
            
            break;
        case Slider::Type::FLOAT:
            if (castedBasePtr->active) nk_slider_float(castedBasePtr->nctx, castedBasePtr->minValue, castedBasePtr->floatValue.get(), castedBasePtr->maxValue, castedBasePtr->valPerStep);
            else {
                float valuef = *castedBasePtr->intValue.get();
                nk_slider_float(castedBasePtr->nctx, castedBasePtr->minValue, &valuef, castedBasePtr->maxValue, castedBasePtr->valPerStep);
            }
            break;
    }
}
void DrawSlider::End() {
    if (!castedBasePtr->active) {
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);
        nk_style_pop_color(castedBasePtr->nctx);

        if (castedBasePtr->nctx->style.slider.cursor_normal.type == NK_STYLE_ITEM_COLOR) {
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
        }

        if (castedBasePtr->nctx->style.slider.normal.type == NK_STYLE_ITEM_COLOR) {
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
            nk_style_pop_style_item(castedBasePtr->nctx);
        }
    }
}
void DrawSlider::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<Slider*>(base);
    basePtr = base;
}

WIDGET_SETUP_DEFAULT(Slider)
WIDGET_GET_DEFAULT(Slider)