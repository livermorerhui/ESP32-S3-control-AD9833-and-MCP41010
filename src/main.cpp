#include <Arduino.h>
#include <MD_AD9833.h>
#include <SPI.h>

// --- 优化一：使用 const 定义常量 ---
const uint8_t AD9833_FSYNC_PIN = 10;
const uint8_t MCP41010_CS_PIN  = 9;
const uint8_t MOSI_PIN         = 11;
const uint8_t SCK_PIN          = 12;

// --- 优化四：为魔法数字定义常量名 ---
const uint8_t MCP41XXX_WRITE_CMD = 0x11;

MD_AD9833 AD(AD9833_FSYNC_PIN);

// --- 优化二：用于非阻塞式延迟的变量 ---
unsigned long lastAmplitudeUpdateTime = 0;
const long amplitudeUpdateInterval = 5; // ms, 控制平滑过渡的速度

uint8_t currentAmplitude = 128;
uint8_t targetAmplitude = 128;

// --- 优化三：用于串口读取的缓冲区 ---
const byte serialBufferSize = 32;
char serialBuffer[serialBufferSize];
byte serialBufferIndex = 0;

// 函数声明
void printMenu();
void processSerialCommand(const char* command);
void setFrequency(long freq);
void setWaveform(String waveType);
void resetOutput();
void setPhysicalAmplitude(uint8_t value);

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("\nAD9833 控制器已就绪 (最终完整版 v2)。");

  pinMode(MCP41010_CS_PIN, OUTPUT);
  digitalWrite(MCP41010_CS_PIN, HIGH);
  
  SPI.begin(SCK_PIN, -1, MOSI_PIN, -1);
  AD.begin();

  resetOutput();
  setPhysicalAmplitude(currentAmplitude);

  printMenu();
}

void loop() {
  // --- 优化三：非阻塞式串口读取 ---
  while (Serial.available() > 0) {
    char inChar = Serial.read();
    if (inChar == '\n' || inChar == '\r') {
      if (serialBufferIndex > 0) {
        serialBuffer[serialBufferIndex] = '\0'; // 添加字符串结束符
        processSerialCommand(serialBuffer);
        serialBufferIndex = 0; // 重置缓冲区
      }
    } else if (serialBufferIndex < serialBufferSize - 1) {
      serialBuffer[serialBufferIndex++] = inChar;
    }
  }

  // --- 优化二：非阻塞式平滑步进 ---
  if (currentAmplitude != targetAmplitude) {
    if (millis() - lastAmplitudeUpdateTime >= amplitudeUpdateInterval) {
      lastAmplitudeUpdateTime = millis();
      if (currentAmplitude < targetAmplitude) currentAmplitude++;
      else currentAmplitude--;
      setPhysicalAmplitude(currentAmplitude);
    }
  }
}

// 打印操作菜单函数 (完整实现)
void printMenu() {
  Serial.println("\n--------------------");
  Serial.println("请输入指令:");
  Serial.println("  f<频率>   - 设置频率 (例如: f15000)");
  Serial.println("  w<波形>    - 设置波形 (sine, tri, sq)");
  Serial.println("  a<幅度>    - 设置幅度 (0-255 for MCP41010)");
  Serial.println("  reset / off - 关闭输出 (直线状态)");
  Serial.println("--------------------");
}

// 处理串口指令的函数 (完整实现)
void processSerialCommand(const char* command) {
  String cmdStr = String(command); // 仅在此处临时转换为String以便于操作
  cmdStr.toLowerCase();

  Serial.print("收到指令: ");
  Serial.println(cmdStr);

  if (cmdStr == "reset" || cmdStr == "off") {
    targetAmplitude = 0;
    resetOutput();
    return;
  }

  char commandType = cmdStr.charAt(0);
  String commandValue = cmdStr.substring(1);
  long value = commandValue.toInt();

  switch (commandType) {
    case 'f':
      setFrequency(value);
      break;
    case 'w':
      setWaveform(commandValue);
      break;
    case 'a':
      if (value >= 0 && value <= 255) {
        targetAmplitude = value;
        Serial.print("幅度目标已设置为: "); Serial.println(targetAmplitude);
      } else {
        Serial.println("错误: 幅度值必须在 0-255 之间。");
      }
      break;
    default:
      Serial.println("未知指令。");
      printMenu();
      break;
  }
}

// 设置硬件幅度的函数 (完整实现)
void setPhysicalAmplitude(uint8_t value) {
  digitalWrite(MCP41010_CS_PIN, LOW);
  SPI.transfer(MCP41XXX_WRITE_CMD);
  SPI.transfer(value);
  digitalWrite(MCP41010_CS_PIN, HIGH);
}

// 设置频率的函数 (完整实现)
void setFrequency(long freq) {
  if (freq >= 0 && freq <= 25000000) { // AD9833的理论上限是25MHz
    AD.setFrequency(MD_AD9833::CHAN_0, freq);
    Serial.print("频率已设置为: ");
    Serial.print(freq);
    Serial.println(" Hz");
  } else {
    Serial.println("错误: 频率超出有效范围 (0-25MHz)。");
  }
}

// 设置波形的函数 (完整实现)
void setWaveform(String waveType) {
  if (waveType == "sine") {
    AD.setMode(MD_AD9833::MODE_SINE);
    Serial.println("波形已设置为: 正弦波 (SINE)");
  } else if (waveType == "tri" || waveType == "triangle") {
    AD.setMode(MD_AD9833::MODE_TRIANGLE);
    Serial.println("波形已设置为: 三角波 (TRIANGLE)");
  } else if (waveType == "sq" || waveType == "square") {
    AD.setMode(MD_AD9833::MODE_SQUARE1);
    Serial.println("波形已设置为: 方波 (SQUARE)");
  } else {
    Serial.println("错误: 未知波形。请使用 'sine', 'tri', 或 'sq'。");
  }
}

// 复位输出的函数 (完整实现)
void resetOutput() {
  AD.setMode(MD_AD9833::MODE_OFF);
  Serial.println("输出已关闭 (直线状态)。");
}

