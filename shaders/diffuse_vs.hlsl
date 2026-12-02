//--------------------------------------------------------------
// Diffuse vertex shader
//
// Transforms a vertex of a 3D mesh to the screen and its normal to world
// space for the lighting.
//--------------------------------------------------------------

struct vertex_input
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;

    // 1 on the seam of a rigidly skinned part, 0 anywhere else: a seam
    // vertex is placed by the seam matrix below, not by the world matrix
    float follows_parent : TEXCOORD1;

    // Set by renderer_3d for every draw, like the constants: where the seam
    // vertices go (the parent of the part's bone), as the four columns of
    // its world matrix and the three rows of its normal matrix. A mesh that
    // is not a rigidly skinned part gets its own world matrix here.
    float4 seam_world_0 : TEXCOORD2;
    float4 seam_world_1 : TEXCOORD3;
    float4 seam_world_2 : TEXCOORD4;
    float4 seam_world_3 : TEXCOORD5;
    float3 seam_normal_row_0 : TEXCOORD6;
    float3 seam_normal_row_1 : TEXCOORD7;
    float3 seam_normal_row_2 : TEXCOORD8;
};

struct pixel_input
{
    float4 position : SV_POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
};

// Set by renderer_3d for every draw (must match mesh_constants in renderer_3d.cpp)
struct mesh_constants
{
    // Object space to world space: where the mesh is
    float4x4 world;

    // Rows of the matrix that turns object space normals into world space
    // (the inverse transpose of the world matrix). Constants are read in
    // rows of four floats, so each float3 shares its row with one setting.
    float3 normal_row_0;
    float lit;          // 1 when the scene's light shades the mesh, 0 when not
    float3 normal_row_1;
    float alpha_cutoff; // pixels with less alpha are not drawn (material::alpha_cutoff)
    float3 normal_row_2;
    float padding;      // fills the last row

    float4 base_color;
};

[[vk::push_constant]] ConstantBuffer<mesh_constants> constants : register(b0);

// Set by renderer_3d once a frame, and again when the camera changes (must
// match frame_data in renderer_3d.cpp)
[[vk::binding(0, 3)]] cbuffer frame_data : register(b2)
{
    float4x4 view_projection; // world space to the screen: the camera
    float4 camera_position;   // where the camera is in world space; w is 1
};

pixel_input main(vertex_input input)
{
    const float3x3 normal_matrix = float3x3(constants.normal_row_0, constants.normal_row_1, constants.normal_row_2);
    const float4 world_position = mul(constants.world, float4(input.position, 1.0f));

    // The same for a seam vertex, with the seam's matrices
    const float3x3 seam_normal_matrix = float3x3(input.seam_normal_row_0, input.seam_normal_row_1, input.seam_normal_row_2);
    const float4 seam_position = input.seam_world_0 * input.position.x + input.seam_world_1 * input.position.y
                               + input.seam_world_2 * input.position.z + input.seam_world_3;

    // follows_parent is exactly 0 or 1, so this picks one of the two
    pixel_input output;
    output.position = mul(view_projection, lerp(world_position, seam_position, input.follows_parent));
    output.normal = lerp(mul(normal_matrix, input.normal), mul(seam_normal_matrix, input.normal), input.follows_parent);
    output.uv = input.uv;

    return output;
}
