# QtSTM32SmartHome

基于 Qt5 Widgets 和 STM32F103C8T6 的智能家居上位机演示系统。

## 功能

- 本地登录：默认账号 `admin`，默认密码 `123456`
- SQLite 本地数据库：自动创建 `smarthome.db`
- 串口通信：使用 `QSerialPort` 连接 STM32
- 实时监控：温度、湿度、光照、人体感应、门窗状态、设备状态
- 动态曲线：使用 `QtCharts` 绘制温湿度折线图
- 设备控制：风扇、卧室灯、客厅灯、继电器、情景模式
- 历史记录：查看近 24 小时传感器数据
- 阈值报警：温度高于 30°C、湿度高于 80% 或低于 30% 时提醒

## 串口协议

STM32 上传文本帧，以换行符结尾：

```text
T=25.6;H=60;L=320;P=1;D=0;FAN=0;BED=1;LIV=0;REL=0
```

字段说明：

- `T`: 温度
- `H`: 湿度
- `L`: 光照强度
- `P`: 人体感应，`1` 有人，`0` 无人
- `D`: 门窗状态，`1` 打开，`0` 关闭
- `FAN`: 风扇
- `BED`: 卧室灯
- `LIV`: 客厅灯
- `REL`: 继电器

上位机下发指令：

```text
FAN=1
BED=0
MODE=HOME
```

## 构建

```powershell
qmake QtSTM32SmartHome.pro
mingw32-make
```

生成程序：

```text
release/QtSTM32SmartHome.exe
```

如果直接双击运行提示缺少 Qt DLL，可以在 Qt Creator 中打开 `.pro` 运行，或使用 Qt 自带的 `windeployqt` 部署运行库。
