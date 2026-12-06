"""Import the seven centered colored bodies and their registered Seven performance mesh."""
import hashlib
import json
from pathlib import Path
import struct

from coast_group_character import arrays, pack_mesh


def seven_parts(data):
    magic, version, total, size, fmt = struct.unpack_from("<4sIII4s",data)
    if (magic,version,total,fmt)!=(b"glTF",2,len(data),b"JSON"):
        raise ValueError("Expected Seven's embedded studio GLB")
    model=json.loads(data[20:20+size]);binary=data[28+size:]
    nodes={node["name"]:node for node in model["nodes"]}
    names=[f"Seven_Cell{i:02}" for i in range(1,8)]+["Seven_Features"]
    if set(nodes)!=set(names):
        raise ValueError("Seven needs all seven reusable cell identities and his separate features")
    results=[]
    for index,name in enumerate(names):
        node=nodes[name]
        translation=node.get("translation",[0,0,0])
        expected=(.76+index*.8) if index<7 else 0.
        if abs(translation[1]-expected)>.0001 or translation[0] or translation[2] or "matrix" in node or "rotation" in node or "scale" in node:
            raise ValueError(f"Unexpected root or pivot for {name}")
        mesh=model["meshes"][node["mesh"]];batches=[]
        for prim in mesh["primitives"]:
            mat=model["materials"][prim["material"]]
            pos=arrays(model,binary,prim["attributes"]["POSITION"])
            normal=arrays(model,binary,prim["attributes"]["NORMAL"])
            indices=[v[0] for v in arrays(model,binary,prim["indices"])]
            batches.append((mat,pos,normal,indices))
        final=pack_mesh("SM_Coast"+name,batches)
        if index<7 and (len(batches)!=1 or abs(final[3][0]+40)>.01 or abs(final[3][1]-40)>.01):
            raise ValueError(f"{name} needs one 80 cm body about its own center")
        results.append(final)
    return results


def import_seven():
    import unreal
    from coast_character import import_mesh

    project=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    originals=project/"SourceArt/Characters/SM_CoastSeven_Study01.glb"
    folder=project/"Saved/CoastCharacterImport"
    folder.mkdir(parents=True,exist_ok=True)
    for name,buffer,materials,bounds in seven_parts(originals.read_bytes()):
        source=folder/(name+".glb")
        if not source.exists() or source.read_bytes()!=buffer:source.write_bytes(buffer)
        import_mesh(source,hashlib.sha256(buffer).hexdigest(),materials,bounds,"/Game/Coast/Characters/Seven")
