#include "../../include/NLUtils/NLGToolkit/Widgets.hpp"
#include "../../include/NLUtils/NLGToolkit/Toolkit.hpp"


using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;

uint64_t IDManager::next = 1;
std::vector<uint64_t> IDManager::free;
std::unordered_map<uint64_t,uint32_t> IDManager::refs;
NLLogger IDManager::Logger;


uint64_t IDManager::Acquire() {
    Logger.Setup(NL_LOGGER_PRODUCTION,"Widget ID Manager");
    uint64_t id;
    if (free.empty()) {
        id = next++;
    } else {
        id = free.back();
        free.pop_back();
    }
    refs[id] = 1;
    Logger.Info("ID Acqured",NLLogger::GRAY_B,false,"id:"+std::to_string(id));
    return id;
}
void IDManager::Ref(uint64_t id) {
    Logger.Setup(NL_LOGGER_PRODUCTION,"Widget ID Manager");
    Logger.Info("ID Referenced",NLLogger::GRAY_B,false,"id:"+std::to_string(id));
    refs[id]++;
}
void IDManager::Unref(uint64_t id) {
    Logger.Setup(NL_LOGGER_PRODUCTION,"Widget ID Manager");
    Logger.Info("ID Unreferenced",NLLogger::GRAY_B,false,"id:"+std::to_string(id));
    auto it = refs.find(id);
    if (it == refs.end()) return;
    if (--it->second == 0) {
        refs.erase(it);
        free.push_back(id);
    }
}



void DrawStack::Setup(struct nk_context* nctx,NLGT::AppWindow* win) {
    Logger.Setup(NL_LOGGER_PRODUCTION,"DrawStack");
    this->win = win;
    this->nctx = nctx;
    this->ctx.Logger = &Logger;
    this->ctx.stack = this;
}
void DrawStack::Add(Widget& widget) {
    auto it = Widgets.find(widget.id);
    if (it == Widgets.end()) {
        Widgets[widget.id] = widget.Get();
        Widgets[widget.id].get()->Setup(nctx);
        if (widget.parentid != UINT64_MAX) {
            auto pt_it = Widgets.find(widget.parentid);
            if (pt_it != Widgets.end()) {
                pt_it->second.get()->drawCmds.get()->AddCommand(widget.id,Widgets[widget.id].get()->drawCmds);
            }
            else {
                Logger.Warning("Parent ["+ std::to_string(widget.parentid) +"] is not found" NLGT_DEBUG_ACTION_STACK(widget));
            }
        }
        else {
            this->drawCmds.AddCommand(widget.id,Widgets[widget.id].get()->drawCmds);
        }
    }
    else {
        std::string prnt = widget.parentid != UINT64_MAX ?  std::to_string(widget.parentid) : "none";
        Logger.Warning("Widget ["+ std::to_string(widget.id) +"] is with parent ["+prnt+"] already added" NLGT_DEBUG_ACTION_STACK(widget));
    }

    Logger.Info("Widget ["+ std::to_string(widget.id) +"] is with parent ["+std::to_string(widget.parentid)+"] added",NLLogger::LIGHTBLUE,false);
}
void DrawStack::Delete(Widget& widget) {
    auto it = Widgets.find(widget.id);
    auto itp = Widgets.find(widget.parentid);
    if (widget.parentid != UINT64_MAX) {
        if (itp != Widgets.end()) { 
            if (it != Widgets.end()) {
                itp->second.get()->drawCmds.get()->DelCommand(widget.id);
            }
            else {
                Logger.Warning("Widget is not found" NLGT_DEBUG_ACTION_STACK(widget));
            }
        }
        else {
            Logger.Warning("Parent Widget ["+std::to_string(widget.parentid)+"] is not found" NLGT_DEBUG_ACTION_STACK(widget));
        }
    }
    else {
        if (it != Widgets.end()) {
            this->drawCmds.DelCommand(it->first);
        }
        else {
            Logger.Warning("Widget ["+std::to_string(widget.id)+"] is not found" NLGT_DEBUG_ACTION_STACK(widget));
        }
    }
    std::vector<uint64_t> toDelete;
    forel& [id,element] inside(Widgets) {
        if (element.get()->__toDelete) {
            toDelete.push_back(id);
        }
    }
    forel& tdId inside(toDelete) {
        Widgets.erase(tdId);
    }

}

void DrawStack::Delete(uint64_t widget) {
    auto it = Widgets.find(widget);
    if (it == Widgets.end()) {
        Logger.Warning("Widget ["+std::to_string(widget)+"] is not found");
        return;
    }

    auto itp = Widgets.find(it->second->parentid);
    if (itp == Widgets.end()) {
        Logger.Warning("Widget ["+std::to_string(it->second->parentid)+"] parent is not found");
        return;
    }
    if (it->second->parentid != UINT64_MAX) {
        itp->second.get()->drawCmds.get()->DelCommand(widget);
    }
    else {
        this->drawCmds.DelCommand(it->first);   
    }
    std::vector<uint64_t> toDelete;
    forel& [id,element] inside(Widgets) {
        if (element.get()->__toDelete) {
            toDelete.push_back(id);
        }
    }
    forel& tdId inside(toDelete) {
        Widgets.erase(tdId);
    }

}

void DrawStack::Draw() {
    ctx.winSize = win->GetCurrentWinSize();
    this->drawCmds.Begin(&ctx);
    this->drawCmds.Body();
}



bool DrawCommand::AddCommand(uint64_t id, std::shared_ptr<DrawCommand> dc) {
    auto it = body.find(id);
    if (it == body.end()) {
        body[id] = dc;
        return true;
    }
    return false;
}
bool DrawCommand::DelCommand(uint64_t id) {
    auto it = body.find(id);
    if (it != body.end()) {
        it->second.get()->DeleteAll();
        body.erase(id); 
        return true;
    }
    return false;
}
void DrawCommand::DeleteAll() {
    forel& [id,el] inside(body) {
        el.get()->DeleteAll();
    }
    body.clear();
    basePtr->__toDelete = true;
}

DrawCommand::~DrawCommand() {
    if (basePtr && basePtr->onDelete) basePtr->onDelete(this->basePtr,ctx);
}

void DrawCommand::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr && basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;
}

void NLGT::Widgets::DrawStack::SetCustomData(std::shared_ptr<void> data) {
    this->ctx.customData = data;
}

void DrawCommand::Body() {
    forel& [id,bodyCommands] inside(body) {
        auto* cmds = bodyCommands.get();
        cmds->Begin(ctx);
        cmds->Body();
        cmds->End();
    }
}
void DrawCommand::Setup(Widget* base) {
    basePtr = base;
}


