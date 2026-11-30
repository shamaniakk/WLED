import sys, os, re, shutil
src, wled = sys.argv[1], sys.argv[2]
os.makedirs(os.path.join(wled, 'usermods', 'RP_effects'), exist_ok=True)
shutil.copy(os.path.join(src, 'rp_effects.h'), os.path.join(wled, 'usermods', 'RP_effects', 'rp_effects.h'))
p = os.path.join(wled, 'wled00', 'usermods_list.cpp'); s = open(p).read()
a = '  #ifdef USERMOD_AUDIOREACTIVE\n  UsermodManager::add(new AudioReactive());\n  #endif\n'
assert s.count(a) == 1, 'register anchor'
s = s.replace(a, a + '\n  #ifdef USERMOD_RPFX\n  UsermodManager::add(new RPEffectsUsermod());\n  #endif\n')
i = s.index('#ifdef USERMOD_AUDIOREACTIVE\n')
s = s[:i] + '#ifdef USERMOD_RPFX\n  #include "../usermods/RP_effects/rp_effects.h"\n#endif\n\n' + s[i:]
open(p, 'w').write(s)
p = os.path.join(wled, 'platformio.ini'); s = open(p).read()
a = '-D WLED_RELEASE_NAME=\\"ESP32\\" #-D WLED_DISABLE_BROWNOUT_DET\n  ${esp32.AR_build_flags}'
assert s.count(a) == 1, 'platformio anchor'
s = s.replace(a, a + ' -D USERMOD_RPFX')
open(p, 'w').write(s)
print('RP effects applied')
