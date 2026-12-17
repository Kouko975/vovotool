# 国服与国际服 7.3 适配

模块 0.1.40 在同一个 APK 中包含两份 ARM64 配置。游戏版本均为 `7.3.0_49735282_49816948`。游戏主进程按包名选表，原生模块再核对 `libyuanshen.so` 的 GNU Build ID。未知进程、缺失或不匹配的 Build ID 都会阻止原生挂接。通过后，各功能仍需通过自己的指纹校验。

| 区服 | 配置 | 包名 | Build ID |
| --- | --- | --- | --- |
| 国服 | [cn-7.3.json](../profiles/cn-7.3.json) | `com.miHoYo.Yuanshen` | `4747e8f0e2caf1134bc77e435e18a0580ca09b51` |
| 国际服 | [global-7.3.json](../profiles/global-7.3.json) | `com.miHoYo.GenshinImpact` | `fb64838841d8e283d2746dda269ef9269838a17f` |

### 更新一个区服

1. 只编辑该区服的 JSON。`slots` 记录单例和事件类型槽，`layout` 记录对象字段及引擎数据位置，`classes` 记录运行时校验用的混淆类名。各功能列表中的 `rva` 为十进制，`bytes` 为该位置的 16 字节十六进制指纹。这两个构建的代码段 RVA 与文件偏移相同。
2. 对照新版本的声明、调用点和原始 ARM64 库，复核参数、字段类型、偏移、槽位以及代码语义。更新 `version`、`buildId` 和 `sha256`。更换配置文件名时，同步修改生成器中的 `PROFILES`。新版本如果改变函数签名或对象关系，还需要修改实现和用例。
3. 在仓库根目录执行下列命令，提交 JSON 与生成的 `app/src/main/cpp/profile.hpp`。不要手改头文件。日常构建只检查头文件是否同步，不需要游戏文件。

```powershell
python tools/generate_profile.py
python tools/generate_profile.py --check --cn path/to/cn/libyuanshen.so --global path/to/global/libyuanshen.so
python tools/test_android.py -s DEVICE_SERIAL
python tools/build.py
```

`--cn`、`--global` 可单独提供。带库检查会验证 SHA-256、Build ID 和所有指纹。字节匹配不能证明函数语义、调用约定或字段含义正确。

### 行为与验证

- 共用键鼠、地图与菜单拖动、视角、画质、拍照、UID、快捷操作、队伍、角色显示等原生逻辑。原有功能等级和开关仍然适用。扫码入口依赖国服账号 SDK，仅在国服显示。国际服使用原生 HoYoverse 登录。
- `settings_cn` 与 `settings_os` 分别保存用户设置。旧版 `settings` 仅在国服配置为空时迁移。游戏按调用 UID 读取本服设置。切换首页区服会清空旧状态和待执行的一次性请求。
- 国际服 7.2 dump 用于确认旧入口用途。7.3 按两服声明、字段及 ARM64 指令重新核对。每服 92 个地址通过对应游戏库的指纹检查。国际服类名字段通过实机确认。两个版本的指针和结构布局不可混用。
- 魅族 20 Pro，Android API 36。国际服 7.3 冷启动到 HoYoverse 邮箱登录页，确认键鼠规则生效，`stage=2`、`mode=2`，鼠标和键盘更新计数增长。修正 Vulkan 实例和设备两类入口地址冲突后，图形诊断由 `-7` 恢复至 `0`。未登录，未发起额外游戏资源下载。
- 本次通过 3 项 JVM 测试与 13 个 Android ARM64 测试程序，覆盖两服的 Build ID、输入对象链、界面栈、指纹隔离和地图菜单模拟。国际服未验证登录后场景、实物键鼠操作或画质覆盖效果。国服原版实机结果见[国服记录](7.3-adaptation.md)，本次未重启国服。
