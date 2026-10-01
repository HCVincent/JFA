"""Version the leaf study and reject a measured neighboring atlas island."""
def climbing_source(code):
    code=code.replace("'M_LV_OrganizedLeaf'","'M_LV_ClimbingLeaf'").replace("'M_LV_OrganizedBakedLeaf'","'M_LV_ClimbingBakedLeaf'")
    code=code.replace("/SM_OrganizedIvy_'+p['name']+'_V1'","/SM_OrganizedIvy_'+p['name']+'_V2'")
    # The small-leaf envelope touches the next photograph's petiole. The padded
    # rectangle contains no selected-blade alpha (checked against source pixels).
    patch="""source=source.replace('return lerp(Mask,1,Petiole)*Life;', 'float2 p=Atlas*4096;float foreign=(UV.y>=6&&UV.y<8&&p.x>1513&&p.x<1571&&p.y>1860&&p.y<1890)?1:0;return lerp(Mask*(1-foreign),1,Petiole)*Life;')
source=source.replace("{'Mask':component(m,d,'a'),'Petiole':petiole,'Life':life}","{'Atlas':atlas,'UV':uv,'Mask':component(m,d,'a'),'Petiole':petiole,'Life':life}")
"""
    assert 'exec(source)\nleaf=' in code
    return code.replace('exec(source)\nleaf=',patch+'exec(source)\nleaf=')
