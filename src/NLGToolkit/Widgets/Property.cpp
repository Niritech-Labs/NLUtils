#include "../../../include/NLUtils/NLGToolkit/Widgets.hpp"

using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;

void DrawProperty::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;
    if (!castedBasePtr->active) {
    if (castedBasePtr->nctx->style.property.normal.type == NK_STYLE_ITEM_COLOR) {
        struct nk_style_item disabled = castedBasePtr->nctx->style.property.normal;
        disabled.data.color = NewBrightness(disabled.data.color, DISABLED_FACTOR);

        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.normal, disabled);
        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.hover, disabled);
        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.active, disabled);
    }

    if (castedBasePtr->nctx->style.property.inc_button.normal.type == NK_STYLE_ITEM_COLOR) {
        struct nk_style_item incDisabled = castedBasePtr->nctx->style.property.inc_button.normal;
        incDisabled.data.color = NewBrightness(incDisabled.data.color, DISABLED_FACTOR);

        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.inc_button.normal, incDisabled);
        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.inc_button.hover, incDisabled);
        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.inc_button.active, incDisabled);
    }

    if (castedBasePtr->nctx->style.property.dec_button.normal.type == NK_STYLE_ITEM_COLOR) {
        struct nk_style_item decDisabled = castedBasePtr->nctx->style.property.dec_button.normal;
        decDisabled.data.color = NewBrightness(decDisabled.data.color, DISABLED_FACTOR);

        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.dec_button.normal, decDisabled);
        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.dec_button.hover, decDisabled);
        nk_style_push_style_item(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.dec_button.active, decDisabled);
    }

    struct nk_color borderDisabled = NewBrightness(castedBasePtr->nctx->style.property.border_color, DISABLED_FACTOR);
    struct nk_color labelDisabled = NewBrightness(castedBasePtr->nctx->style.property.label_normal, DISABLED_FACTOR);

    struct nk_color incTextDisabled = NewBrightness(castedBasePtr->nctx->style.property.inc_button.text_normal, DISABLED_FACTOR);
    struct nk_color decTextDisabled = NewBrightness(castedBasePtr->nctx->style.property.dec_button.text_normal, DISABLED_FACTOR);

    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.border_color, borderDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.label_normal, labelDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.label_hover, labelDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.label_active, labelDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.inc_button.text_normal, incTextDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.inc_button.text_hover, incTextDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.inc_button.text_active, incTextDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.dec_button.text_normal, decTextDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.dec_button.text_hover, decTextDisabled);
    nk_style_push_color(castedBasePtr->nctx, &castedBasePtr->nctx->style.property.dec_button.text_active, decTextDisabled);
    }
}


void DrawProperty::Body() {
    switch (castedBasePtr->propertyType) {
        case Property::Type::INT:
            if (castedBasePtr->active) nk_property_int(castedBasePtr->nctx, castedBasePtr->text.c_str(), (int)castedBasePtr->minValue, castedBasePtr->intProperty.get(), (int)castedBasePtr->maxValue, (int)castedBasePtr->valPerStep, castedBasePtr->incPerPixel);
            else {
                int property = *castedBasePtr->intProperty.get();
                nk_property_int(castedBasePtr->nctx, castedBasePtr->text.c_str(), (int)castedBasePtr->minValue, &property, (int)castedBasePtr->maxValue, (int)castedBasePtr->valPerStep, castedBasePtr->incPerPixel);
            }
            break;
        case Property::Type::FLOAT:
            if (castedBasePtr->active) nk_property_float(castedBasePtr->nctx, castedBasePtr->text.c_str(), castedBasePtr->minValue, castedBasePtr->floatProperty.get(), castedBasePtr->maxValue, castedBasePtr->valPerStep, castedBasePtr->incPerPixel);
            else {
                float propertyf = *castedBasePtr->floatProperty.get();
                nk_property_float(castedBasePtr->nctx, castedBasePtr->text.c_str(), castedBasePtr->minValue, &propertyf, castedBasePtr->maxValue, castedBasePtr->valPerStep, castedBasePtr->incPerPixel);
            }
            break;
        
    }
}
void DrawProperty::End() {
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

    if (castedBasePtr->nctx->style.property.dec_button.normal.type == NK_STYLE_ITEM_COLOR) {
        nk_style_pop_style_item(castedBasePtr->nctx);
        nk_style_pop_style_item(castedBasePtr->nctx);
        nk_style_pop_style_item(castedBasePtr->nctx);
    }

    if (castedBasePtr->nctx->style.property.inc_button.normal.type == NK_STYLE_ITEM_COLOR) {
        nk_style_pop_style_item(castedBasePtr->nctx);
        nk_style_pop_style_item(castedBasePtr->nctx);
        nk_style_pop_style_item(castedBasePtr->nctx);
    }

    if (castedBasePtr->nctx->style.property.normal.type == NK_STYLE_ITEM_COLOR) {
        nk_style_pop_style_item(castedBasePtr->nctx);
        nk_style_pop_style_item(castedBasePtr->nctx);
        nk_style_pop_style_item(castedBasePtr->nctx);
    }
    }
}
void DrawProperty::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<Property*>(base);
    basePtr = base;
}

WIDGET_SETUP_DEFAULT(Property)
WIDGET_GET_DEFAULT(Property)