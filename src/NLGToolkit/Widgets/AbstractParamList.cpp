#include "../../../include/NLUtils/NLGToolkit/Widgets.hpp"
#include <map>

using namespace NLGT::Widgets;
using namespace NLGT::DrawCommands;


struct APLData {
    std::unordered_map<std::string,bool> custom;
    uint64_t counter = 0;
    uint64_t addBtnLayId = 0;
};


void DrawAbstractParamList::Begin(Widgets::StackContext *ctx) {
    if (basePtr && basePtr->onSetup && !setupCb) {basePtr->onSetup(basePtr,ctx); setupCb = true;}
    if(basePtr->onUpdate) basePtr->onUpdate(this->basePtr,ctx);
    this->ctx = ctx;

    auto data = reinterpret_cast<APLData*>(custom);


    //addButton prepare
    if (data->custom["dynamic"] != castedBasePtr->dynamic && castedBasePtr->dynamic) {
        Layout layAddBtn(castedBasePtr->id, IDType::ParentID);
        layAddBtn.height = castedBasePtr->paramHeight;
                
        Button addBut(layAddBtn,IDType::ID);
        addBut.buttonType = Button::Type::SYMBOL;
        addBut.symbolType = nk_symbol_type::NK_SYMBOL_PLUS;
        addBut.LeftClick = [this,data](glm::vec2 pos, bool state) {
            castedBasePtr->AddParam(std::to_string(data->counter));
            data->counter++;
        };
        
        if(castedBasePtr->size.x == -1) layAddBtn.SetPosition(addBut,0);
        else layAddBtn.SetPosition(addBut,castedBasePtr->size.x,0);


        ctx->stack->Add(layAddBtn);
        ctx->stack->Add(addBut);
        data->addBtnLayId = layAddBtn.id;
        toDraw.push_back(layAddBtn.id);

        data->custom["dynamic"] = castedBasePtr->dynamic;
    }
    if (data->custom["dynamic"] != castedBasePtr->dynamic && !castedBasePtr->dynamic) {
        data->custom["dynamic"] = castedBasePtr->dynamic;
        std::erase(toDraw,data->addBtnLayId);
        ctx->stack->Delete(data->addBtnLayId);
        forel& [iwid,pw] inside(castedBasePtr->params) {
            if (pw.second != nullptr) {
                ctx->stack->Delete(iwid);
                std::erase(toDraw,iwid);
                pw.second = nullptr;
            }
        }
    }

    //params update
    if (data->custom["hideNames"] != castedBasePtr->hideNames) {
        data->custom["hideNames"] = castedBasePtr->hideNames;
        forel& [iwid,pw] inside(castedBasePtr->params) {
            if (pw.second != nullptr) {
                ctx->stack->Delete(iwid);
                std::erase(toDraw,iwid);
                pw.second = nullptr;
            }
        }
    }
    
    //deleting
    forel& toDel inside(castedBasePtr->__toDeleteIW__) {
        ctx->stack->Delete(toDel);
        std::erase(toDraw,toDel);
    }
    castedBasePtr->__toDeleteIW__.clear();




    //adding
    forel& [id,iw] inside(castedBasePtr->params) {
        if (iw.second == nullptr) {
            auto res = castedBasePtr->reference.construct_as_ptr<Widget>(NLEL::PtrType::Shared);
            if (res != nullptr) {
                IDManager::Unref(res->id);
                res->id = IDManager::Acquire();
                //element
                Layout lay(castedBasePtr->id, id);
                lay.height = castedBasePtr->paramHeight;

                Label lablName(lay,IDType::ID);
                lablName.labelType = Label::Type::BASE;
                lablName.text = iw.first;

                Button delBut(lay,IDType::ID);
                delBut.buttonType = Button::Type::SYMBOL;
                delBut.symbolType = nk_symbol_type::NK_SYMBOL_X;
                delBut.LeftClick = [this,id](glm::vec2 pos, bool state) {
                    castedBasePtr->DelParam(id);
                };


                if (castedBasePtr->size.x == -1) {
                    if (!castedBasePtr->hideNames) lay.SetPosition(lablName,0);
                    lay.SetPosition(res->id,1);
                    if (castedBasePtr->dynamic) lay.SetPosition(delBut,castedBasePtr->paramHeight,2);
                }
                else {
                    float elsize = castedBasePtr->size.x;
                    if (!castedBasePtr->hideNames) elsize = elsize/2;
                    if (castedBasePtr->dynamic) elsize -= castedBasePtr->paramHeight / 2;

                    if (!castedBasePtr->hideNames) lay.SetPosition(lablName,elsize,0);
                    lay.SetPosition(res->id,elsize,1);
                    if (castedBasePtr->dynamic) lay.SetPosition(delBut,castedBasePtr->paramHeight,2);
                }


                //drawingPrepare
                if (castedBasePtr->dynamic) {
                    if (!toDraw.empty()) toDraw.insert(toDraw.end()-1,lay.id);
                    else toDraw.push_back(lay.id);
                }
                else toDraw.push_back(lay.id);

                res->parentid = lay.id;
                ctx->stack->Add(lay);
                ctx->stack->Add(lablName);
                ctx->stack->Add(*res);
                ctx->stack->Add(delBut);
                std::shared_ptr<Widget> nres = ctx->stack->GetWidget<Widget>(res->id);
                iw.second = nres;
            }
        }
    }


}

int DrawAbstractParamList::whatDrawRequest() {
    return this->toDraw.size();
}


DrawAbstractParamList::~DrawAbstractParamList() {
    auto data = reinterpret_cast<APLData*>(custom);
    delete data;
    castedBasePtr->ClearParams();
}

void DrawAbstractParamList::Body() {
    forel& id inside(toDraw) {
        if (body.contains(id)) {
            auto* cmds = body[id].get();
            cmds->Begin(ctx);
            cmds->Body();
            cmds->End();
        }
    }
}
void DrawAbstractParamList::End() {}
void DrawAbstractParamList::Setup(Widget* base) {
    castedBasePtr = dynamic_cast<AbstractParamList*>(base);
    basePtr = base;

    custom = new APLData();
    auto data = reinterpret_cast<APLData*>(custom);
    data->custom["dynamic"] = !castedBasePtr->dynamic;
    data->custom["hideNames"] = !castedBasePtr->hideNames;

}

WIDGET_SETUP_DEFAULT(AbstractParamList)
WIDGET_GET_DEFAULT(AbstractParamList)


void AbstractParamList::ClearParams() {
    forel& [idp,par] inside(params) {
        if (par.second != nullptr) {
            __toDeleteIW__.push_back(idp);
        }
        IDManager::Unref(idp);
    }
    params.clear();

}

bool AbstractParamList::DelParam(uint64_t id) {
    auto it = params.find(id);
    if (it != params.end()) {
        params.erase(id);
        __toDeleteIW__.push_back(id);
        IDManager::Unref(id);
        return true;
    }
    return false;
}

uint64_t AbstractParamList::AddParam(std::string name) {
    auto newId = IDManager::Acquire();
    IDManager::Ref(newId);
    params[newId] = {name,nullptr};
    return newId;
}

bool AbstractParamList::SetParamName(uint64_t id,std::string newName) {
    auto it = params.find(id);
    if (it != params.end()) {
        it->second.first = newName;
        return true;
    }
    return false;
}