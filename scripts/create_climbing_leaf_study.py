"""Render the versioned V2 kit with the established isolated-leaf cameras."""
import os
source_path=os.path.join(os.path.dirname(__file__),'create_leaf_study.py')
study=open(source_path,encoding='utf-8').read()
exec(open(os.path.join(os.path.dirname(__file__),'climbing_leaf_source.py'),encoding='utf-8').read())
study=climbing_source(study)
study=study.replace('/LV_LeafStudy','/LV_ClimbingLeafStudy').replace('DA_LeafStudy','DA_ClimbingLeafStudy')
exec(compile(study,source_path,'exec'))
