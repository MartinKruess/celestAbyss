"""Facet shading shared by the ice lance preview and its material studies."""
from collections import defaultdict

import unreal as u
from HealerIceReviewMaterials import EDIT, connect, expression, ice, output, texture


def mark_creases(mesh, vertices, faces):
    normals, neighbors = [], defaultdict(list)
    for face_id, face in enumerate(faces):
        a,b,c = (vertices[i] for i in face)
        normal = (b-a).cross(c-a)
        normals.append(normal / max(.00001, normal.length()))
        for i in range(3):
            edge = tuple(sorted((face[(i+1)%3], face[(i+2)%3])))
            neighbors[edge].append(face_id)

    uv = u.GeometryScript_UVs
    uv.set_num_uv_sets(mesh, 2)
    for fid, face in enumerate(faces):
        scores = []
        for i in range(3):
            edge = tuple(sorted((face[(i+1)%3], face[(i+2)%3])))
            other = next(index for index in neighbors[edge] if index != fid)
            scores.append(1 - normals[fid].dot(normals[other]))
        corner = scores.index(max(scores))
        p,a,b = [vertices[face[(corner+k)%3]] for k in range(3)]
        strength = min(1., max(0., (scores[corner]-.07)*3))
        if min(a.z,b.z) < 4:
            strength = 0.
        altitude = (p-a).cross(b-a).length() / max(.001,(b-a).length())
        # build_mesh supplies Unreal with winding (0,2,1). U is the
        # distance in cm from the chosen crease, V its angular strength.
        coords = [u.Vector2D(altitude if j == corner else 0.,strength) for j in (0,2,1)]
        uv.set_mesh_triangle_u_vs(mesh, 1, fid, u.GeometryScriptUVTriangle(*coords),
                                  fid < len(faces)-1)


def shader(mat, code, inputs):
    node = expression(mat, u.MaterialExpressionCustom, 480, 950,
                      output_type=u.CustomMaterialOutputType.CMOT_FLOAT3, code=code)
    pins = []
    for name in inputs:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    node.set_editor_property("inputs", pins)
    for name, source in inputs.items():
        connect(source, node, name)
    return node


def depth_ice(colour, main=False, own_surface=False):
    name = "M_Lance09FractureReflection" if main else f"M_LanceDepthIce_{colour:02}"
    if own_surface:
        name = f"M_LanceDepthNative_{colour:02}"
    mat = ice(name, colour, 3, .055 if own_surface else .045, .88 if own_surface else .24)
    assert mat
    colour_pin = u.MaterialProperty.MP_BASE_COLOR
    base = EDIT.get_material_property_input_node(mat, colour_pin)
    if mat.get_editor_property("blend_mode") == u.BlendMode.BLEND_MASKED:
        return mat
    # Screen-door coverage writes ordinary per-pixel depth for interlocking shards.
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    mat.set_editor_property("dither_opacity_mask", True)
    coverage = expression(mat, u.MaterialExpressionConstant, -450, 1200, r=.96)
    output(coverage, u.MaterialProperty.MP_OPACITY_MASK)
    uv = expression(mat, u.MaterialExpressionTextureCoordinate, -700, 880)
    if main:
        edge = expression(mat, u.MaterialExpressionTextureCoordinate, -680, 1020, coordinate_index=1)
        normal = expression(mat, u.MaterialExpressionPixelNormalWS, -620, 1100)
        view = expression(mat, u.MaterialExpressionCameraVectorWS, -620, 1190)
        sheen = shader(mat, """
float3 H = normalize(normalize(float3(.55,-.59,.60))+normalize(V));
float reflection = pow(saturate(dot(normalize(N),H)), 5.);
float grain = dot(Base.rgb,float3(.21,.72,.07));
float patch = smoothstep(.12,.47,grain) * (.45+.55*pow(.5+.5*sin(U.y*3.8+U.x*4.3),2.));
float glint = exp2(-1.1*Edge.x*Edge.x)*Edge.y*patch*reflection;
return Base*.55 + float3(.78,.89,1.)*glint*.75;
""", {"Base":base, "U":uv, "Edge":edge, "N":normal, "V":view})
        output(sheen, u.MaterialProperty.MP_EMISSIVE_COLOR)
    elif own_surface:
        normal_map = texture(colour, "Normal")
        assert normal_map
        normal = expression(mat, u.MaterialExpressionTextureSample, -520, 870,
                            texture=normal_map, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        connect(uv, normal, "UVs")
        output(normal, u.MaterialProperty.MP_NORMAL)
    else:
        uv.set_editor_property("u_tiling", 2.6)
        uv.set_editor_property("v_tiling", 2.6)
        detail = expression(mat, u.MaterialExpressionTextureSample, -520, 760,
                            texture=texture(1,"BaseColor"))
        normal = expression(mat, u.MaterialExpressionTextureSample, -520, 870,
                            texture=texture(1,"Normal"), sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        connect(uv,detail,"UVs")
        connect(uv,normal,"UVs")
        output(normal,u.MaterialProperty.MP_NORMAL)
        textured = shader(mat, """
float relief = dot(Detail.rgb,float3(.2126,.7152,.0722));
float contrast = lerp(.44,1.33,smoothstep(.18,.76,relief));
return Base*contrast;
""", {"Base":base, "Detail":detail})
        output(textured,colour_pin)
        bounce = expression(mat,u.MaterialExpressionMultiply,700,790,const_b=.38)
        connect(textured,bounce,"A")
        output(bounce,u.MaterialProperty.MP_EMISSIVE_COLOR)
    EDIT.recompile_material(mat)
    return mat
