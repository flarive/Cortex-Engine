#include "../../../include/models/loaders/assimp_mesh_loader.h"

#include "../../../include/managers/log_manager.h"
#include "../../../include/managers/filesystem_manager.h"
#include "../../../include/managers/texture_manager.h"

#include "../../../include/models/loaders/assimp_glm_helpers.h"

#include "../../../include/singleton.h"




void engine::AssimpMeshLoader::loadModel(const std::string& path, bool loadAnimation, bool flipUVs)
{
    loadModel(path, loadAnimation, flipUVs, nullptr);
}

void engine::AssimpMeshLoader::loadModel(const std::string& path, bool loadAnimation, bool flipUVs, const std::shared_ptr<Material>& customMaterial)
{
    m_customMaterial = customMaterial;

    // read file via ASSIMP
    Assimp::Importer importer;

    auto flags = 0x0;
    flags |= aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace;

    if (flipUVs)
        flags |= aiProcess_FlipUVs;

    // retrieve the directory path of the filepath
    m_directory = FileSystemManager::getDirectoryPath(path);

    // retrieve the filename of the filepath
    m_filename = FileSystemManager::getFileName(path);

    const aiScene* scene = importer.ReadFile(path, flags);

    // check for errors
    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) // if is Not Zero
    {
        logger.error("Model loading error : {}", importer.GetErrorString());
        return;
    }

    // check for bones or not
    for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
        aiMesh* mesh = scene->mMeshes[i];
        if (mesh->HasBones())
        {
            m_hasBones = true;
            m_skeleton = std::make_unique<engine::Skeleton>();
        }

        m_numberOfVertices += mesh->mNumVertices;
    }

    // process ASSIMP's root node recursively
    processNode(scene->mRootNode, scene);

    if (m_hasBones)
    {
        // build full skeleton
        buildSkeleton(scene);

        if (loadAnimation)
        {
            // all mixamo models (such as xbot) have a default animation (idle, bindpose, tpose...)
            m_hasAnimations = scene->HasAnimations();

            // build a neutral bind-pose animation
            //computeBindPoseMatrices();

            // Meshes can now safely receive bind-pose matrices
            for (unsigned int i = 0; i < m_meshes.size(); i++)
            {
                // the node object only contains indices to index the actual objects in the scene. 
                // the scene contains all the data, node is just to keep stuff organized (like relations between nodes).
                std::shared_ptr<Mesh> mesh = m_meshes[i];
                //mesh->setBindPoseMatrices(m_finalBindPoseMatrices);
                //mesh->setHasBones(m_hasBones);
                mesh->setIsSkinned(m_hasBones);
                mesh->setHasAnimations(m_hasAnimations);
            }
        }
    }

    m_numberOfMeshes += scene->mNumMeshes;
}


// processes a node in a recursive fashion. Processes each individual mesh located at the node and repeats this process on its children nodes (if any).
void engine::AssimpMeshLoader::processNode(aiNode* node, const aiScene* scene)
{
    // process each mesh located at the current node
    for (unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        // the node object only contains indices to index the actual objects in the scene. 
        // the scene contains all the data, node is just to keep stuff organized (like relations between nodes).
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        m_meshes.push_back(processMesh(mesh, scene));
    }

    // after we've processed all of the meshes (if any) we then recursively process each of the children nodes
    for (unsigned int i = 0; i < node->mNumChildren; i++)
    {
        processNode(node->mChildren[i], scene);
    }
}

std::shared_ptr<engine::Mesh> engine::AssimpMeshLoader::processMesh(aiMesh* mesh, const aiScene* scene)
{
    SceneSettings& sceneSettings = engine::Singleton::getInstance()->sceneSettings();

    // Data to fill
    std::vector<engine::Vertex> vertices{}; // Pre-allocate space
    std::vector<unsigned int> indices{};
    std::vector<engine::Texture> textures{};

    // Reserve space to avoid reallocations
    indices.reserve(mesh->mNumFaces * 3); // Assuming each face is a triangle
    vertices.reserve(mesh->mNumVertices);

    // walk through each of the mesh's vertices
    for (unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        Vertex vertex{ glm::vec3(0.0f, 0.0f, 0.0f) };

        if (m_hasBones)
            setVertexBoneDataToDefault(vertex);


        m_hasNormals = mesh->HasNormals();
        m_hasTangents = mesh->HasTangentsAndBitangents();
        m_hasTexCoords = mesh->HasTextureCoords(0);


        // positions
        vertex.position = AssimpGLMHelpers::GetGLMVec(mesh->mVertices[i]);

        // normals
        if (m_hasNormals)
            vertex.normal = AssimpGLMHelpers::GetGLMVec(mesh->mNormals[i]);

        // texture coordinates
        if (m_hasTexCoords && mesh->mTextureCoords[0])
        {
            // a vertex can contain up to 8 different texture coordinates. We thus make the assumption that we won't 
            // use models where a vertex can have multiple texture coordinates so we always take the first set (0).
            vertex.texCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
        }
        else
        {
            vertex.texCoords = glm::vec2(0.0f, 0.0f);
        }

        
        if (m_hasTangents)
        {
            // tangent
            vertex.tangent = glm::vec3(mesh->mTangents[i].x, mesh->mTangents[i].y, mesh->mTangents[i].z);

            // bitangent
            vertex.bitangent = glm::vec3(mesh->mBitangents[i].x, mesh->mBitangents[i].y, mesh->mBitangents[i].z);
        }


        vertices.emplace_back(std::move(vertex));
    }



    // now wak through each of the mesh's faces (a face is a mesh its triangle) and retrieve the corresponding vertex indices.
    for (unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        aiFace face = mesh->mFaces[i];
        // retrieve all indices of the face and store them in the indices vector
        for (unsigned int j = 0; j < face.mNumIndices; j++)
            indices.emplace_back(face.mIndices[j]);
    }


    // process materials
    aiMaterial* aimaterial = scene->mMaterials[mesh->mMaterialIndex];
    // we assume a convention for sampler names in the shaders. Each diffuse texture should be named
    // as 'texture_diffuseN' where N is a sequential number ranging from 1 to MAX_SAMPLER_NUMBER. 
    // Same applies to other texture as the following list summarizes:
    // diffuse: texture_diffuseN
    // specular: texture_specularN
    // normal: texture_normalN



    // get colors
    aiColor4D ambient, diffuse, specular;
    aiGetMaterialColor(aimaterial, AI_MATKEY_COLOR_AMBIENT, &ambient);
    aiGetMaterialColor(aimaterial, AI_MATKEY_COLOR_DIFFUSE, &diffuse);
    aiGetMaterialColor(aimaterial, AI_MATKEY_COLOR_SPECULAR, &specular);

    if (m_customMaterial)
    {
        // use a user defined material
        m_materials.push_back(m_customMaterial);
    }
    else
    {
        std::shared_ptr<Material> material{};

        if (sceneSettings.method == RenderMethod::PBR)
        {
            material = loadPBRMaterial(scene, aimaterial);
        }
        else
        {
            material = loadBlinnPhongMaterial(scene, aimaterial);
        }
    
        m_materials.push_back(material);
    }

    // load all textures asynchronously
    if (m_materials.back()->hasTextureMap())
        m_materials.back()->loadTexturesAsync();

    // load boneIds and weights
    if (m_hasBones)
        extractBoneWeightForVertices(vertices, mesh, scene);

    // return a mesh object created from the extracted mesh data
    auto meshPtr = std::make_shared<Mesh>(mesh->mName.C_Str(), std::move(vertices), std::move(indices), m_materials.back());
    meshPtr->setHasNormals(m_hasNormals);
    meshPtr->setHasTangents(m_hasTangents);
    meshPtr->setHasTexCoords(m_hasTexCoords);

    return meshPtr;
}

void engine::AssimpMeshLoader::extractBoneWeightForVertices(std::vector<Vertex>& vertices, aiMesh* mesh, const aiScene* scene)
{
    if (!m_skeleton)
        return;

    for (unsigned int boneIndex = 0; boneIndex < mesh->mNumBones; ++boneIndex)
    {
        aiBone* aiBone = mesh->mBones[boneIndex];
        std::string boneName = aiBone->mName.C_Str();

        int skeletonIndex = findSkeletonBoneIndex(boneName);

        // Create new skeleton bone if missing
        if (skeletonIndex < 0)
        {
            SkeletonBone newBone{};
            newBone.name = boneName;
            newBone.parentIndex = -1; // will be fixed in buildSkeleton()
            newBone.offset = AssimpGLMHelpers::ConvertMatrixToGLMFormat(aiBone->mOffsetMatrix);
            newBone.localBindTransform = glm::inverse(newBone.offset);

            skeletonIndex = m_skeleton->addSkeletonBone(newBone);
        }

        // Apply weights
        for (unsigned int w = 0; w < aiBone->mNumWeights; ++w)
        {
            int vertexId = aiBone->mWeights[w].mVertexId;
            float weight = aiBone->mWeights[w].mWeight;

            assert(vertexId < vertices.size());
            setVertexBoneData(vertices[vertexId], skeletonIndex, weight);
        }
    }
}


/// <summary>
/// ARM combined textures (ao + metalness + roughness)
/// </summary>
/// <param name="scene"></param>
/// <param name="mat"></param>
/// <returns></returns>
bool engine::AssimpMeshLoader::isARMSingleTexture(const aiScene* scene, aiMaterial* mat)
{
    aiString str1{};
    aiString str2{};
    aiString str3{};

    for (unsigned int i = 0; i < mat->GetTextureCount(aiTextureType_AMBIENT_OCCLUSION); i++)
    {
        mat->GetTexture(aiTextureType_AMBIENT_OCCLUSION, i, &str1);
    }

    if (str1.length == 0)
    {
        for (unsigned int i = 0; i < mat->GetTextureCount(aiTextureType_LIGHTMAP); i++)
        {
            mat->GetTexture(aiTextureType_LIGHTMAP, i, &str1);
        }
    }

    if (str1.length == 0)
    {
        for (unsigned int i = 0; i < mat->GetTextureCount(aiTextureType_SHEEN); i++)
        {
            mat->GetTexture(aiTextureType_SHEEN, i, &str1);
        }
    }

    for (unsigned int i = 0; i < mat->GetTextureCount(aiTextureType_METALNESS); i++)
    {
        mat->GetTexture(aiTextureType_METALNESS, i, &str2);
    }

    for (unsigned int j = 0; j < mat->GetTextureCount(aiTextureType_DIFFUSE_ROUGHNESS); j++)
    {
        mat->GetTexture(aiTextureType_DIFFUSE_ROUGHNESS, j, &str3);
    }

    return str1 == str2 && str2 == str3;
}

/// <summary>
/// MR combined textures (metalness + roughness)
/// </summary>
/// <param name="scene"></param>
/// <param name="mat"></param>
/// <returns></returns>
bool engine::AssimpMeshLoader::isMRSingleTexture(const aiScene* scene, aiMaterial* mat)
{
    aiString str1{};
    aiString str2{};

    for (unsigned int i = 0; i < mat->GetTextureCount(aiTextureType_METALNESS); i++)
    {
        mat->GetTexture(aiTextureType_METALNESS, i, &str1);
    }

    for (unsigned int j = 0; j < mat->GetTextureCount(aiTextureType_DIFFUSE_ROUGHNESS); j++)
    {
        mat->GetTexture(aiTextureType_DIFFUSE_ROUGHNESS, j, &str2);
    }

    return str1 == str2;
}

std::shared_ptr<engine::Material> engine::AssimpMeshLoader::loadPBRMaterial(const aiScene* scene, aiMaterial* mat)
{
    std::shared_ptr<Material> material{};

    std::string texDiffuseFullPath{};
    std::string texNormalFullPath{};
    std::string texMetalnessFullPath{};
    std::string texRoughnessFullPath{};
    std::string texAmbientOcclusionFullPath{};
    std::string texHeightFullPath{};
    std::string texEmissiveFullPath{};
    std::string texOpacityFullPath{};

    std::string texArmFullPath{};
    std::string texRmFullPath{};

    bool useARMTexture = false;
    bool useMRTexture = false;

    
    texDiffuseFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_DIFFUSE);
    texNormalFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_NORMALS);
    texMetalnessFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_METALNESS);
    texRoughnessFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_DIFFUSE_ROUGHNESS);
    texAmbientOcclusionFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_AMBIENT_OCCLUSION);

    if (texAmbientOcclusionFullPath.empty())
    {
        texAmbientOcclusionFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_LIGHTMAP);
    }

    if (texAmbientOcclusionFullPath.empty())
    {
        texAmbientOcclusionFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_SHEEN);
    }

    texHeightFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_HEIGHT);
    texEmissiveFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_EMISSIVE);
    texOpacityFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_OPACITY);

    if (useARMTexture = isARMSingleTexture(scene, mat))
    {
        texArmFullPath = texAmbientOcclusionFullPath;
    }
    else if (useMRTexture = isMRSingleTexture(scene, mat))
    {
        texRmFullPath = texMetalnessFullPath;
    }
   


    aiColor4D aiBaseColorFactor(1, 1, 1, 1);
    mat->Get(AI_MATKEY_BASE_COLOR, aiBaseColorFactor);
    Color baseColorFactor{ aiBaseColorFactor.r, aiBaseColorFactor.g, aiBaseColorFactor.b, aiBaseColorFactor.a };

    if (useARMTexture && !texArmFullPath.empty())
    {
        material = std::make_shared<PBRMaterial>(CombinedTexture::ARM, baseColorFactor,
            texDiffuseFullPath, texNormalFullPath, texArmFullPath, texAmbientOcclusionFullPath, texHeightFullPath, texEmissiveFullPath, texOpacityFullPath);
    }
    else if (useMRTexture && !texRmFullPath.empty())
    {
        material = std::make_shared<PBRMaterial>(CombinedTexture::RM, baseColorFactor,
            texDiffuseFullPath, texNormalFullPath, texRmFullPath, texAmbientOcclusionFullPath, texHeightFullPath, texEmissiveFullPath, texOpacityFullPath);
    }
    else
    {
        material = std::make_shared<PBRMaterial>(baseColorFactor,
            texDiffuseFullPath, texNormalFullPath, texMetalnessFullPath, texRoughnessFullPath, texAmbientOcclusionFullPath, texHeightFullPath, texEmissiveFullPath, texOpacityFullPath);
    }

    if (!material->hasTextureMap())
    {
        material = std::make_shared<PBRMaterial>(baseColorFactor);
    }

    material->setName(mat->GetName().C_Str());

    return material;
}

std::shared_ptr<engine::Material> engine::AssimpMeshLoader::loadBlinnPhongMaterial(const aiScene* scene, aiMaterial* mat)
{
    float shininess = 1.0f;

    std::string texDiffuseFullPath{};
    std::string texSpecularFullPath{};
    std::string texNormalFullPath{};
    std::string texHeightFullPath{};
    std::string texEmissiveFullPath{};
    std::string texOpacityFullPath{};


    texDiffuseFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_DIFFUSE);
    texSpecularFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_SPECULAR);
    texNormalFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_NORMALS);
    texHeightFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_HEIGHT);
    texOpacityFullPath = getTexture(scene, mat, aiTextureType::aiTextureType_OPACITY);


    aiColor4D aiBaseColorFactor(1, 1, 1, 1);
    mat->Get(AI_MATKEY_BASE_COLOR, aiBaseColorFactor);
    Color baseColorFactor{ aiBaseColorFactor.r, aiBaseColorFactor.g, aiBaseColorFactor.b, aiBaseColorFactor.a };

    // TODO, get shininess from assimp

    std::shared_ptr<Material> material = std::make_shared<BlinnPhongMaterial>(baseColorFactor, texDiffuseFullPath, texSpecularFullPath, texNormalFullPath, texHeightFullPath, texEmissiveFullPath, texOpacityFullPath, shininess);

    material->setName(mat->GetName().C_Str());

    return material;
}

engine::TextureSlot engine::AssimpMeshLoader::getTextureSlot(aiTextureType type) const
{
    switch (type)
    {
        case aiTextureType_DIFFUSE:             return TextureSlot::Diffuse;
        case aiTextureType_SPECULAR:            return TextureSlot::Specular;
        case aiTextureType_NORMALS:             return TextureSlot::Normal;
        case aiTextureType_METALNESS:           return TextureSlot::Metallic;
        case aiTextureType_DIFFUSE_ROUGHNESS:   return TextureSlot::Roughness;
        case aiTextureType_AMBIENT_OCCLUSION:   return TextureSlot::AO;
        case aiTextureType_HEIGHT:              return TextureSlot::Height;
        case aiTextureType_EMISSIVE:            return TextureSlot::Emissive;
        case aiTextureType_OPACITY:             return TextureSlot::Opacity;
        //case TextureSlot::ARM:      return "texture_arm";
        //case TextureSlot::RM:       return "texture_rm";
    }

    return TextureSlot::Unknown;
}

std::string engine::AssimpMeshLoader::getTexture(const aiScene* scene, aiMaterial* mat, aiTextureType type)
{
    const TextureSlot slot = getTextureSlot(type);
    
    for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
    {
        aiString str{};
        mat->GetTexture(type, i, &str);

        // TODO use FileSystemManager !!!
        std::string filename = str.C_Str(); // safe conversion
        std::string path = std::format("{}\\{}", this->m_directory, filename);
        

        // Check if texture was already loaded
        bool skip = std::find(m_requestLoadingTextures.begin(), m_requestLoadingTextures.end(), path) != m_requestLoadingTextures.end();

        if (skip)
            return path;

        if (filename[0] == '*')
        {
            // Embedded texture from model, load them synchronously
            int index = std::atoi(str.C_Str() + 1);
            const aiTexture* aiTex = scene->mTextures[index];


            TextureDataNew textureData;

            if (aiTex->mHeight == 0)
            {
                // embedded and compressed
                textureData = engine::TextureManager::loadTextureFromMemory(reinterpret_cast<unsigned char*>(aiTex->pcData), aiTex->mWidth, aiTex->mFilename.C_Str());
            }
            else
            {
                // embedded and uncompressed
                textureData = engine::TextureManager::loadUncompressedTexture(reinterpret_cast<const unsigned char*>(aiTex->pcData), aiTex->mWidth, aiTex->mHeight);
            }

            // Cache result
            TextureManagerInternal::textureCache[path] = std::make_shared<Texture>(slot, path, textureData);
            //TextureManagerInternal::textureDataCache[path] = TextureData{ result.textureID, reinterpret_cast<unsigned char*>(aiTex->pcData), path, result.width, result.height, result.nbComponents, result.thumbnailLevel };
            // ?????????????????????
            TextureManagerInternal::textureDataCache[path] = TextureData{ 0, reinterpret_cast<unsigned char*>(aiTex->pcData), path, textureData.width, textureData.height, textureData.channels, 0 };
        }

        // just to avoid loading 2 times the same texture path
        m_requestLoadingTextures.push_back(path);

        return path;
    }

    return "";
}

void engine::AssimpMeshLoader::buildSkeleton(const aiScene* scene)
{
    bool rootSet = false;

    std::function<void(const aiNode*, int)> traverse =
        [&](const aiNode* node, int parentIndex)
        {
            std::string nodeName = node->mName.C_Str();
            int skeletonIndex = findSkeletonBoneIndex(nodeName);

            if (skeletonIndex >= 0)
            {
                SkeletonBone& bone = m_skeleton->getSkeletonBone(skeletonIndex);

                if (!rootSet)
                {
                    m_skeleton->setSkeletonRootIndex(skeletonIndex);
                    rootSet = true;
                }

                bone.parentIndex = parentIndex;

                glm::mat4 globalBindPose = glm::inverse(bone.offset);

                glm::mat4 parentGlobal = glm::mat4(1.0f);
                if (parentIndex != -1)
                    parentGlobal = glm::inverse(m_skeleton->getSkeletonBone(parentIndex).offset);

                bone.localBindTransform = glm::inverse(parentGlobal) * globalBindPose;

                parentIndex = skeletonIndex;
            }

            for (unsigned int i = 0; i < node->mNumChildren; i++)
                traverse(node->mChildren[i], parentIndex);
        };

    traverse(scene->mRootNode, -1);
}

//void engine::AssimpMeshLoader::computeBindPoseMatrices()
//{
//    m_finalBindPoseMatrices.clear();
//    m_finalBindPoseMatrices.reserve(m_skeleton->getSkeletonBones().size());
//
//    for (int i = 0; i < m_skeleton->getSkeletonBones().size(); i++)
//    {
//        glm::mat4 global = computeGlobalFromSkeleton(i);
//        glm::mat4 offset = m_skeleton->getSkeletonBone(i).offset;
//
//        m_finalBindPoseMatrices.push_back(global * offset);
//    }
//}

//glm::mat4 engine::AssimpMeshLoader::computeGlobalFromSkeleton(int index)
//{
//    glm::mat4 global = m_skeleton->getSkeletonBone(index).localBindTransform;
//
//    int parent = m_skeleton->getSkeletonBone(index).parentIndex;
//    while (parent != -1)
//    {
//        global = m_skeleton->getSkeletonBone(parent).localBindTransform * global;
//        parent = m_skeleton->getSkeletonBone(parent).parentIndex;
//    }
//
//    return global;
//}

engine::AssimpMeshLoader::~AssimpMeshLoader()
{
    logger.trace("AssimpMeshLoader destructor called");
}