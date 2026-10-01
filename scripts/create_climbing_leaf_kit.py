"""Versioned sculpted leaf kit; keep the accepted technical V1 checkpoint intact."""
import os,unreal
source_path=os.path.join(os.path.dirname(__file__),'create_leaf_study.py')
kit=open(source_path,encoding='utf-8').read().split('lib=unreal.EditorAssetLibrary')[0]
exec(open(os.path.join(os.path.dirname(__file__),'climbing_leaf_source.py'),encoding='utf-8').read())
kit=climbing_source(kit)
exec(compile(kit,source_path,'exec'))
unreal.log('CLIMBING_LEAF_KIT_PASS')
