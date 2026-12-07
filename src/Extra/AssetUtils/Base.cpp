#include "../../../include/NLUtils/Extra/AssetsUtils.hpp"
void AssetManager::Shutdown() {
    for (GLuint s : shaders) glDeleteProgram(s);
    for (GLuint t : textures) glDeleteTextures(1, &t);
    shaders.clear();
    textureCache.clear();
    textures.clear();
    for (GLModelObject* obj : GLModels) delete obj;
    GLModels.clear();
    GLModelCache.clear();

    for (Model* m : models) delete m;
    models.clear();
    modelCache.clear();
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