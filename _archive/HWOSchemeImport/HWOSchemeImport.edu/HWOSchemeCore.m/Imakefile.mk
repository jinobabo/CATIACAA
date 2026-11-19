# HWOSchemeCore.m - Imakefile.mk (v01) : pure C++14 core (no CAA module)
#   UTF-8 sources with BOM (Korean report messages). MSVC: keep /utf-8 or the BOM.
BUILT_OBJECT_TYPE = SHARED LIBRARY
LINK_WITH = JS0GROUP
OS = Windows
LOCAL_CCFLAGS = /utf-8 /EHsc
