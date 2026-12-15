#include "../../../include/NLUtils/NLGToolkit/Widgets.hpp"

using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;

void DrawProgress::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;
}
void DrawProgress::Body() {
    nk_size current = *castedBasePtr->currentValue.get();
    if(castedBasePtr->active) nk_progress(castedBasePtr->nctx, &current, castedBasePtr->maxValue, castedBasePtr->modifyable);
    else nk_progress(castedBasePtr->nctx, &current, castedBasePtr->maxValue,false);
    *castedBasePtr->currentValue.get() = (float)current;
}
void DrawProgress::End() {}
void DrawProgress::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<Progress*>(base);
    basePtr = base;
}

WIDGET_SETUP_DEFAULT(Progress)
WIDGET_GET_DEFAULT(Progress)