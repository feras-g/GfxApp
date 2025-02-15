struct Material
{
    int baseColorTexId;
    int metallicRoughnessTexId;
    int roughnessTexId;
    int emissiveTexId;
    int normalTexId;
    bool doubleSided = false;
    bool unlit = false;
    float emissiveColor[3];
    float emissiveStrength;
};