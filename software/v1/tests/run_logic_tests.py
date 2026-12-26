from pathlib import Path
import subprocess,sys,io,json
work=Path(__file__).parent
deps=work/'testdeps'
if deps.exists():sys.path.insert(0,str(deps))
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_R0,UC_ARM_REG_PC
from elftools.elf.elffile import ELFFile
root=Path(sys.argv[1]) if len(sys.argv)>1 else (work.parent if work.name=='tests' else Path('D:/codexworkspace/STM32_project01_chaoshengbocejuyi/xinshengbei/code2.0'))
suite=sys.argv[2] if len(sys.argv)>2 else 'logic'
tool=Path('D:/STM32peitaoruanjian/Keil5/ARM/ARMCLANG/bin')
obj=work/'test_logic.o'; axf=work/'test_logic.axf'
name='test_'+suite+'.c'
src=root/'tests'/name if (root/'tests'/name).exists() else work/name
sources=[src]+([root/'oled.c'] if suite=='oled' else [])
includes=['Core/Inc','Drivers/STM32F1xx_HAL_Driver/Inc','Drivers/CMSIS/Include','Drivers/CMSIS/Device/ST/STM32F1xx/Include','.']
objects=[]
for index,source in enumerate(sources):
    obj=work/('test_'+suite+str(index)+'.o');objects.append(str(obj))
    cmd=[str(tool/'armclang.exe'),'--target=arm-arm-none-eabi','-mcpu=cortex-m3','-mthumb','-O1','-std=c99','-ffunction-sections','-DSTM32F103xB','-DUSE_HAL_DRIVER']
    cmd+=['-I'+str(root/p) for p in includes]+['-c',str(source),'-o',str(obj)]
    subprocess.run(cmd,check=True)
subprocess.run([str(tool/'armlink.exe')]+objects+['--entry=logic_run_tests','--ro_base=0x08000000','--rw_base=0x20000000','--output='+str(axf)],check=True)
elf=ELFFile(io.BytesIO(axf.read_bytes()))
uc=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
uc.mem_map(0x08000000,0x20000);uc.mem_map(0x20000000,0x10000)
for seg in elf.iter_segments():
    if seg['p_type']=='PT_LOAD':uc.mem_write(seg['p_vaddr'],seg.data())
uc.reg_write(UC_ARM_REG_SP,0x2000fff0);uc.reg_write(UC_ARM_REG_LR,0x0801fff1)
uc.emu_start(elf.header['e_entry']|1,0x0801fff0,count=10000000)
if uc.reg_read(UC_ARM_REG_PC)!=0x0801fff0:
    raise RuntimeError('Test did not reach its return address')
result=uc.reg_read(UC_ARM_REG_R0)
print(json.dumps({'suite':suite,'result':'PASS' if result==0 else 'FAIL','failed_check':result,'execution':'actual ARM Cortex-M3 instructions, no physical peripherals'},indent=2))
sys.exit(0 if result==0 else 1)
