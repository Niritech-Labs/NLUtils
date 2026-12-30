#include "../../../include/NLUtils/Extra/AssetsUtils.hpp"
#include <algorithm>

static void destroyGLMO(GLModelObject* obj) {
    if (!obj) return;
    if (obj->vao) glDeleteVertexArrays(1, &obj->vao);
    if (obj->vbo) glDeleteBuffers(1, &obj->vbo);
    if (obj->ibo) glDeleteBuffers(1, &obj->ibo);
    if (obj->materialsSSBO) glDeleteBuffers(1, &obj->materialsSSBO);
    if (obj->indirectBuffer) glDeleteBuffers(1, &obj->indirectBuffer);
    if (obj->instanceBuffer) glDeleteBuffers(1, &obj->instanceBuffer);
    if (obj->skeleton.jointBuffer) glDeleteBuffers(1, &obj->skeleton.jointBuffer);
    if (obj->skeleton.inverseBindBuffer) glDeleteBuffers(1, &obj->skeleton.inverseBindBuffer);
    delete obj;
}

void AssetManager::Shutdown() {
    for (GLuint s : shaders) glDeleteProgram(s);
    for (GLuint t : textures) glDeleteTextures(1, &t);
    shaders.clear();
    textureCache.clear();
    textureSizes.clear();
    textures.clear();
    for (GLModelObject* obj : GLModels) destroyGLMO(obj);
    GLModels.clear();
    GLModelCache.clear();

    for (Model* m : models) delete m;
    models.clear();
    modelCache.clear();
}

void AssetManager::DropImage(GLuint id) {
    if (id == 0) return;
    for (auto it = textureCache.begin(); it != textureCache.end(); ) {
        if (it->second == id) {
            textureSizes.erase(it->first);
            it = textureCache.erase(it);
        } else ++it;
    }
    textures.erase(std::remove(textures.begin(), textures.end(), id), textures.end());
    if (GLInit) glDeleteTextures(1, &id);
}

void AssetManager::DropShader(GLuint id) {
    if (id == 0) return;
    auto it = std::find(shaders.begin(), shaders.end(), id);
    if (it == shaders.end()) return;
    shaders.erase(it);
    if (GLInit) glDeleteProgram(id);
}

void AssetManager::DropModel(ModelType type) {
    uint64_t hash = type.GetHash();
    auto glIt = GLModelCache.find(hash);
    if (glIt != GLModelCache.end()) {
        GLModelObject* obj = glIt->second;
        GLModels.erase(std::remove(GLModels.begin(), GLModels.end(), obj), GLModels.end());
        GLModelCache.erase(glIt);
        destroyGLMO(obj);
    }
    auto mIt = modelCache.find(hash);
    if (mIt != modelCache.end()) {
        Model* m = mIt->second;
        models.erase(std::remove(models.begin(), models.end(), m), models.end());
        modelCache.erase(mIt);
        delete m;
    }
}



void AssetManager::Setup() {
    Logger.Setup(NL_LOGGER_PRODUCTION,"AssetManager");
    ColladaLoader.Setup(&Logger,NL_LOGGER_PRODUCTION);
}
void AssetManager::Setup(GLADloadproc proc) {
    Logger.Setup(NL_LOGGER_PRODUCTION,"AssetManager");
    ColladaLoader.Setup(&Logger,NL_LOGGER_PRODUCTION);
    GLInit = true;
    if (!gladLoadGLLoader(proc)) { 
        Logger.Error("GL GLAD init failed",false);
        GLInit = false;
    }
}


AssetManager::AssetManager() {}
AssetManager::AssetManager(GLADloadproc proc) {
    this->Setup(proc);
}