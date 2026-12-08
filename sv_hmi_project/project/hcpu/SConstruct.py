import os
import rtconfig
from building import *

def create_env(proj_path = None):
    # Check SDK 
    SIFLI_SDK = os.getenv('SIFLI_SDK')
    if not SIFLI_SDK:
        print("Please run set_env.bat in root folder of SIFLI SDK to set environment.")
        exit()

    if proj_path:
        lcpu_proj_path = os.path.join(proj_path, '../lcpu')
    else:
        lcpu_proj_path = '../lcpu'   
    lcpu_proj_name = 'lcpu'
    AddChildProj(lcpu_proj_name, lcpu_proj_path, True, core="LCPU")

    if GetDepend('SOC_SF32LB57X') or GetDepend('SOC_SF32LB58X'):
            if proj_path:
                acpu_proj_path = os.path.join(proj_path, '../acpu')
            else:
                acpu_proj_path = '../acpu'
            AddChildProj('acpu', acpu_proj_path, False, core="ACPU")
            
    if proj_path is None:
        # 使用本工程自带的 boot_loader（独立于 SDK）
        hcpu_dir = os.path.dirname(os.path.abspath(__file__))
        bootloader_proj_path = os.path.join(hcpu_dir, '../../../boot_loader/project/sf32lb57x/ram_v2')
        AddChildProj('bootloader', bootloader_proj_path, False)
    
    # Set default compile options
    SifliEnv(proj_path)

    env = Environment(tools = ['mingw'],
        AS = rtconfig.AS, ASFLAGS = rtconfig.AFLAGS,
        CC = rtconfig.CC, CFLAGS = rtconfig.CFLAGS,
        CXX = rtconfig.CXX, CXXFLAGS = rtconfig.CXXFLAGS,
        AR = rtconfig.AR, ARFLAGS = '-rc',
        LINK = rtconfig.LINK, LINKFLAGS = rtconfig.LFLAGS)
    env.PrependENVPath('PATH', rtconfig.EXEC_PATH)
    return env

def build(env):
    # prepare building environment
    objs = PrepareBuilding(env)

    TARGET = os.path.join(env['build_dir'], rtconfig.TARGET_NAME + '.' + rtconfig.TARGET_EXT)
    # make a building
    DoBuilding(TARGET, objs)
