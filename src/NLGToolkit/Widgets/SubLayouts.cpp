#include "../../../include/NLUtils/NLGToolkit/Widgets.hpp"
#include <map>

using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;


int DrawTreeSubLayout::whatDrawRequest() {
    std::map<int,uint64_t> rows;
    forel& [id,dcmd] inside(this->body) {
        auto it = castedBasePtr->positions.find(id);
        if (it != castedBasePtr->positions.end() && !rows.contains(it->second)) {
            rows[it->second] = id;
        }
    }
    forel [order,oid] inside(rows) {
        toDraw.push_back(oid);
    }
    return this->toDraw.size();
}
void DrawTreeSubLayout::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    whatDrawRequest();
    this->ctx = ctx;
    if (castedBasePtr->image.handle.id == 0) {
        if (nk_tree_push_id(castedBasePtr->nctx,castedBasePtr->type,castedBasePtr->name.c_str(),castedBasePtr->state,castedBasePtr->id)) {
            this->beginSuccesful = true;
        }
    }
    else {
        if (nk_tree_image_push_id(castedBasePtr->nctx,castedBasePtr->type,castedBasePtr->image,castedBasePtr->name.c_str(),castedBasePtr->state,castedBasePtr->id)) {
            this->beginSuccesful = true;
        }
    }
    
}
void DrawTreeSubLayout::Body() {
    if (this->beginSuccesful) {
        forel& id inside(toDraw) {
            auto* cmds = body[id].get();
            cmds->Begin(ctx);
            cmds->Body();
            cmds->End();
        }
    }
}
void DrawTreeSubLayout::End() {
    if (beginSuccesful) {
        nk_tree_pop(castedBasePtr->nctx);
        this->beginSuccesful = false;
    }
    toDraw.clear();
}
void DrawTreeSubLayout::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<TreeSubLayout*>(base);
    basePtr = base;
}
WIDGET_SETUP_DEFAULT(TreeSubLayout)
WIDGET_GET_DEFAULT(TreeSubLayout)

void TreeSubLayout::SetPosition(Widget& positionedWidget,int order) {
    auto it = positions.find(positionedWidget.id);
    if (it != positions.end()) it->second = order;
    else positions[positionedWidget.id] = order;
}
void TreeSubLayout::SetPosition(uint64_t positionedWidget,int order) {
    auto it = positions.find(positionedWidget);
    if (it != positions.end()) it->second = order;
    else positions[positionedWidget] = order;
}
bool TreeSubLayout::UnsetPosition(Widget& positionedWidget) {
    auto it = positions.find(positionedWidget.id);
    if (it != positions.end()) {
        positions.erase(positionedWidget.id);
        return true;
    }
    else {
        return false;
    }
}
bool TreeSubLayout::UnsetPosition(uint64_t positionedWidget) {
    auto it = positions.find(positionedWidget);
    if (it != positions.end()) {
        positions.erase(positionedWidget);
        return true;
    }
    else {
        return false;
    }
}
void TreeSubLayout::UnsetPositionAll() {
    positions.clear();
}

int DrawGroupSubLayout::whatDrawRequest() {
    std::map<int,uint64_t> rows;
    forel& [id,dcmd] inside(this->body) {
        auto it = castedBasePtr->positions.find(id);
        if (it != castedBasePtr->positions.end() && !rows.contains(it->second)) {
            rows[it->second] = id;
        }
    }
    forel [order,oid] inside(rows) {
        toDraw.push_back(oid);
    }
    return this->toDraw.size();
}
void DrawGroupSubLayout::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;
    whatDrawRequest();
    if (nk_group_begin(castedBasePtr->nctx,castedBasePtr->name.c_str(),castedBasePtr->flags)) {
        this->beginSuccesful = true;
    }
}
void DrawGroupSubLayout::Body() {
    forel& id inside(toDraw) {
        auto* cmds = body[id].get();
        cmds->Begin(ctx);
        if (this->beginSuccesful) cmds->Body();
        cmds->End();
    }
}
void DrawGroupSubLayout::End() {
    if (beginSuccesful) {
        nk_group_end(castedBasePtr->nctx);
        this->beginSuccesful = false;
    }
    toDraw.clear();
}
void DrawGroupSubLayout::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<GroupSubLayout*>(base);
    basePtr = base;
}
WIDGET_SETUP_DEFAULT(GroupSubLayout)
WIDGET_GET_DEFAULT(GroupSubLayout)

void GroupSubLayout::SetPosition(Widget& positionedWidget,int order) {
    auto it = positions.find(positionedWidget.id);
    if (it != positions.end()) it->second = order;
    else positions[positionedWidget.id] = order;
}
void GroupSubLayout::SetPosition(uint64_t positionedWidget,int order) {
    auto it = positions.find(positionedWidget);
    if (it != positions.end()) it->second = order;
    else positions[positionedWidget] = order;
}
bool GroupSubLayout::UnsetPosition(Widget& positionedWidget) {
    auto it = positions.find(positionedWidget.id);
    if (it != positions.end()) {
        positions.erase(positionedWidget.id);
        return true;
    }
    else {
        return false;
    }
}
bool GroupSubLayout::UnsetPosition(uint64_t positionedWidget) {
    auto it = positions.find(positionedWidget);
    if (it != positions.end()) {
        positions.erase(positionedWidget);
        return true;
    }
    else {
        return false;
    }
}
void GroupSubLayout::UnsetPositionAll() {
    positions.clear();
}