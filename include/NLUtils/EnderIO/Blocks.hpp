#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <cinttypes>
#include "../Logger.hpp"

namespace EnderIO {


class Block {
public:
    Block(std::string name);

    bool operator==(const Block&) const = default; 

    //searches for all parameters in a block. If the recursive flag is enabled, it also searches in child blocks.
    std::vector<std::pair<std::string,std::string>*> FindParameter(std::string paramName,bool recursive = false);
    //Searches for all blocks in a block. If the recursive flag is enabled, it also searches in child blocks.
    std::vector<Block*> FindBlock(std::string paramName,bool recursive = false);

    //adds block
    void AddBlock(Block& block);
    //adds parametr
    void AddParam(std::pair<std::string,std::string>& param);
    //adds parametr
    void AddParam(std::pair<std::string,std::string>&& param);
    //adds parametrs from vector
    void AddParamsFromVector(std::string key,std::vector<std::string>& values);
    //replace all contained blocks
    void SetBlocks(std::vector<Block>& blocks);
    //replace all contained parameters
    void SetParams(std::vector<std::pair<std::string,std::string>>& params);

    //removes all marked objects
    void DeleteMarkedObjects();

    //removes all blocks
    void DeleteAllBlocks();
    //removes all parameters
    void DeleteAllParams();


    //returns all contained parameters
    std::vector<std::pair<std::string,std::string>> GetAllParams();

    //checks the uniqueness of parameter keys
    bool ParamsIsUnique();
    //returns all contained blocks
    std::vector<Block> GetAllBlocks();

    //Converts a list of parameters into a map. Warning: In the case of duplicate elements, the list will be trimmed down to unique elements.
    std::unordered_map<std::string,std::string> GetParamsAsMap();
    //Converts a list of parameters into a map<parameterskey,vector<parametrsValues>>.
    std::unordered_map<std::string,std::vector<std::string>> GetParamsAsVectors();
    //return first finded element or nullptr
    std::pair<std::string,std::string>* GetParam(std::string key);
    //return first finded Block or nullptr
    Block* GetBlock(std::string name);
    
    //checks if there is one parameter with the given key (returns false if the parameter is not found or there is more than one)
    bool ContainsParam(std::string key);
    //checks if there are multiple parameters with the given key (returns false if the parameter is not found or there is only one)
    bool ContainsParams(std::string key);

    //checks if there is one block with the given key (returns false if the blok is not found or there is more than one)
    bool ContainsBlock(std::string name);
    //checks if there are multiple blocks with the given key (returns false if the block is not found or there is only one)
    bool ContainsBlocks(std::string name);

    //marks the parameter for subsequent deletion
    static void markToDelete(std::pair<std::string,std::string>& param);
    //marks the block for subsequent deletion
    static void markToDelete(Block& block);

    //return block name
    std::string GetName();
    //convert data to string
    std::string toStr();
    //checks if the block is empty, the block is considered empty if there are no parameters and no blocks inside
    bool IsEmpty();

protected:
    void resetLevel();
    void updateLevel();

    std::string name;
    std::vector<Block> cBlocks;
    std::vector<std::pair<std::string,std::string>> Params;

    uint16_t level = 1;
    bool toDelete = false;
};

class Blocks : public Block {
public:
    using Block::Block;
    //updates the correct arrangement of the block structure
    void Update();
    //creates a Blocks structure from a string
    static Blocks FromStr(std::string data,NLLogger* Logger = nullptr);
    //creates a new root block by moving all data from the current root block to the new one as a child
    void AddNewRootBlock(std::string name);
};


}