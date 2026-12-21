"""Original preview of exact C++ geometry. Blender-only materials; no UE assets.
Usage: blender -b -t 4 --python Tools/RenderH2VisualPreview.py -- input.csv output.png
"""
import bpy
import csv
import sys
from mathutils import Vector

source, output = sys.argv[sys.argv.index("--")+1:]
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)
def material(name, colors, roughness, metallic, scale, stretch):
    m=bpy.data.materials.new(name);m.use_nodes=True
    nd=m.node_tree.nodes; links=m.node_tree.links
    bs=nd.get("Principled BSDF")
    bs.inputs["Roughness"].default_value=roughness
    bs.inputs["Metallic"].default_value=metallic
    tex=nd.new("ShaderNodeTexNoise");tex.inputs["Scale"].default_value=scale;tex.inputs["Detail"].default_value=3
    coords=nd.new("ShaderNodeTexCoord")
    mul=nd.new("ShaderNodeVectorMath");mul.operation="MULTIPLY";mul.inputs[1].default_value=stretch
    links.new(coords.outputs["Object"],mul.inputs[0]);links.new(mul.outputs[0],tex.inputs["Vector"])
    ramp=nd.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position=.2;ramp.color_ramp.elements[0].color=(*colors[0],1)
    ramp.color_ramp.elements[1].position=.8;ramp.color_ramp.elements[1].color=(*colors[1],1)
    links.new(tex.outputs["Fac"],ramp.inputs[0]);links.new(ramp.outputs[0],bs.inputs["Base Color"])
    bump=nd.new("ShaderNodeBump");bump.inputs["Strength"].default_value=.22;bump.inputs["Distance"].default_value=.012
    links.new(tex.outputs["Fac"],bump.inputs["Height"]);links.new(bump.outputs["Normal"],bs.inputs["Normal"])
    return m
materials=[
    material("Timber core",((.055,.024,.01),(.17,.075,.026)),.76,0,9,(.2,3,7)),
    material("Original timber boards",((.15,.064,.023),(.33,.19,.075)),.72,0,9,(.15,3,8)),
    material("Stone mortar",((.09,.085,.075),(.17,.16,.15)),.9,0,13,(1,1,1)),
    material("Original masonry blocks",((.22,.21,.18),(.43,.39,.33)),.87,0,10,(1,1,1)),
    material("Steel panel",((.055,.09,.095),(.15,.21,.22)),.42,.65,8,(1,1,1)),
    material("Steel ribs",((.14,.18,.19),(.32,.36,.38)),.38,.75,12,(1,1,1)),
]
groups={}
for row in csv.reader(open(source)):
    tier,detail=map(int,row[:2]); x,y,z,sx,sy,sz=(float(v)*.01 for v in row[2:])
    verts,faces=groups.setdefault((tier,detail),([],[]))
    i=len(verts)
    verts.extend([(x+dx*sx/2,y+dy*sy/2,z+dz*sz/2) for dx,dy,dz in [
        (-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]])
    faces.extend([tuple(i+j for j in face) for face in [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]])
for (tier,detail),(verts,faces) in groups.items():
    mesh=bpy.data.meshes.new(f"Geometry_{tier}_{detail}");mesh.from_pydata(verts,[],faces);mesh.update()
    obj=bpy.data.objects.new(mesh.name,mesh);bpy.context.collection.objects.link(obj)
    mesh.materials.append(materials[tier*2+detail])
# studio presentation: actual tested boxes, distinct materials only in Blender.
bpy.ops.mesh.primitive_plane_add(size=200,location=(4.5,0,-.309))
floor=bpy.context.object
floor_mat=bpy.data.materials.new("Studio floor");floor_mat.diffuse_color=(.08,.095,.105,1);floor.data.materials.append(floor_mat)
def aim(o,p):o.rotation_euler=(Vector(p)-o.location).to_track_quat("-Z","Y").to_euler()
bpy.ops.object.camera_add(location=(10.5,-18,10))
cam=bpy.context.object;aim(cam,(4.5,0,1.08));cam.data.type="ORTHO";cam.data.ortho_scale=15.5
scene=bpy.context.scene;scene.camera=cam
for pos,power,size in [((0,-7,11),2600,7),((12,-4,7),1600,6),((4,5,9),2200,7)]:
    bpy.ops.object.light_add(type="AREA",location=pos)
    o=bpy.context.object;o.data.energy=power;o.data.shape="DISK";o.data.size=size;aim(o,(4.5,0,0))
scene.render.engine="CYCLES";scene.cycles.samples=32;scene.cycles.use_denoising=False
scene.world.color=(.22,.22,.22)
scene.render.resolution_x=1500;scene.render.resolution_y=720;scene.render.resolution_percentage=100
scene.render.image_settings.file_format="PNG";scene.render.filepath=output
bpy.ops.render.render(write_still=True)
