#include "../../../include/NLUtils/NLGToolkit/Widgets.hpp"

using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;

void DrawImage::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;
}
void DrawImage::Body() {
    nk_image(castedBasePtr->nctx, castedBasePtr->image);
}
void DrawImage::End() {}
void DrawImage::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<Image*>(base);
    basePtr = base;
}

WIDGET_SETUP_DEFAULT(Image)
WIDGET_GET_DEFAULT(Image)