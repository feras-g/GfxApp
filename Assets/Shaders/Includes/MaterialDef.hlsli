struct Material
{
    uint16_t baseColorTexId;
    uint16_t metallicRoughnessTexId;
    uint16_t roughnessTexId;
    uint16_t emissiveTexId;
    uint16_t normalTexId;
    bool doubleSided = false;
    bool unlit = false;
    float emissiveColor[3];
    float emissiveStrength;
};