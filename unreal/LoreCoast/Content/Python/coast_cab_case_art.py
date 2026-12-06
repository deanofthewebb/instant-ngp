"""Sculpted shelter passengers and the returning Five's horizontal bracing pose."""
import hashlib
from pathlib import Path
from coast_group_character import arrays,pack_mesh,unpack_source


def bracing_five(data):
    model,buf=unpack_source(data)
    batches=[]
    for prim in model["meshes"][0]["primitives"]:
        mat=model["materials"][prim["material"]];name=mat["name"]
        if name=="Five_Cyan":continue
        xyz=arrays(model,buf,prim["attributes"]["POSITION"]);normals=arrays(model,buf,prim["attributes"]["NORMAL"])
        indices=[i[0] for i in arrays(model,buf,prim["indices"])]
        points=[]
        for x,y,z in xyz:
            if name=="Five_IndigoLimbs" and y<1.1:
                # Let the feet carry opposite ends of the new five-cell formation.
                xx=x+(1.34 if x>0 else -1.34); yy=y
            elif name in ("Five_DeepBlueGlove","Five_PalmStar","Five_IndigoLimbs"):
                # The supporting wrist stays at its authored glove cuff on the end cell.
                xx=x+(.94 if x>0 else -1.57); yy=.84+(y-3.70)*.65
            else:
                # Facial expression and numeral face the player, centered on the middle cell.
                xx=x; yy=.81+(y-3.83)*.77
            points.append((xx,yy,z))
        # Re-normalise the vertex normals under the same anisotropic vertical fit.
        fixed=[]
        for (x,y,z),(nx,ny,nz) in zip(xyz,normals):
            scale=1. if name=="Five_IndigoLimbs" and y<1.1 else .65 if name in ("Five_DeepBlueGlove","Five_PalmStar","Five_IndigoLimbs") else .77
            v=(nx,ny/scale,nz);m=sum(n*n for n in v)**.5
            fixed.append(tuple(n/m for n in v) if m>0 else v)
        batches.append((mat,points,fixed,indices))
    return pack_mesh("SM_CoastFive_CaseBrace",batches)


def import_case_props():
    import unreal
    from coast_character import import_mesh
    project=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    for letter in "CAB":
        path=project/"SourceArt/Cab"/f"SM_CoastShelter_{letter}.glb"
        data=path.read_bytes();model,binary=unpack_source(data)
        names={m["name"] for m in model["materials"]}
        heights=[model["accessors"][prim["attributes"]["POSITION"]] for prim in model["meshes"][0]["primitives"]]
        span=(100*min(a["min"][1] for a in heights),100*max(a["max"][1] for a in heights))
        import_mesh(path,hashlib.sha256(data).hexdigest(),names,span,"/Game/Coast/Characters/Cab")
    raw=(project/"SourceArt/Characters/SM_CoastFive_Glove02.glb").read_bytes()
    name,data,materials,bounds=bracing_five(raw)
    out=project/"Saved/CoastCharacterImport"/(name+".glb")
    out.parent.mkdir(parents=True,exist_ok=True)
    if not out.exists() or out.read_bytes()!=data:out.write_bytes(data)
    import_mesh(out,hashlib.sha256(data).hexdigest(),materials,bounds,"/Game/Coast/Characters/Five")
