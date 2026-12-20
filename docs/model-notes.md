# 更换模型 · 恢复的历史笔记

原 Word 文件的压缩包目录损坏，以下为可读取段落。示例类别不代表最终工程。替换时应同时核对头文件、知识数据、链接库和动作映射。

~~~~text
很好的问题！当你更换新的 NanoEdge AI 模型时，需要修改的地方很少。我来给你详细说明：

  📝 需要修改的文件和步骤

  步骤 1️⃣：检查新模型的参数

  首先打开新的 NanoEdgeAI.h 文件，查看以下参数：

  #define AXIS_NUMBER 6           // 轴数量（通常不变）
  #define DATA_INPUT_USER 128     // 每次推理需要的样本数
  #define CLASS_NUMBER 5          // 类别数量 ⚠️ 重点关注

  以及注释中的类别名称示例：
  const char *id2class[CLASS_NUMBER + 1] = {
      "unknown",
      "class1",    // 第1个类别
      "class2",    // 第2个类别
      ...
  };

  步骤 2️⃣：修改 nanoai.c 中的类别映射

  这是唯一需要手动修改的地方！

  打开 Src/nanoai.c，找到 id2class 数组（约第15行），修改为新模型的类别：

  当前代码（5个类别）：
  const char *id2class[CLASS_NUMBER + 1] = {
      "unknown",
      "wave",     // 挥手
      "static",   // 静止
      "rotate",   // 旋转
      "jump",     // 跳跃
      "clap"      // 拍手
  };

  示例：如果新模型有3个类别
  const char *id2class[CLASS_NUMBER + 1] = {
      "unknown",
      "walking",   // 走路
      "running",   // 跑步
      "standing"   // 站立
  };

  示例：如果新模型有7个类别
  const char *id2class[CLASS_NUMBER + 1] = {
      "unknown",
      "idle",      // 空闲
      "walk",      // 走路
      "run",       // 跑步
      "jump",      // 跳跃
      "sit",       // 坐下
      "stand",     // 站立
      "wave"       // 挥手
  };

  ⚠️ 重要规则

  1. 数组大小：必须是 CLASS_NUMBER + 1（包括 "unknown"）
  2. 索引0：必须是 "unknown"
  3. 索引1到N：对应模型的类别1到类别N
  4. 类别顺序：必须与 NanoEdge AI Studio 中定义的顺序一致

  步骤 3️⃣：替换库文件

  替换以下文件：
  Nano/
  ├── NanoEdgeAI.h    ← 替换
  ├── knowledge.h     ← 替换
  └── libneai.a       ← 替换

  步骤 4️⃣：检查采样数量（可选）

  如果新模型的 DATA_INPUT_USER 不是 128，需要修改 main.c 中的显示：

  当前代码：
  #define DATA_BATCH_SIZE 128  // 批量数据大小

  如果新模型需要 256 个样本：
  #define DATA_BATCH_SIZE 256  // 批量数据大小

  但实际上 DATA_BATCH_SIZE 只是用于旧的数据发送功能，现在不需要修改它。真正的样本数量由 NanoEdgeAI.h 中的 DATA_INPUT_USER 定义。

  🛠️ 完整的适配检查清单

    a. 查看新 NanoEdgeAI.h 中的 CLASS_NUMBER
    b. 查看新模型的类别名称（通常在 NanoEdge AI Studio 或文档中）
    c. 修改 Src/nanoai.c 中的 id2class[] 数组
    d. 确保数组大小为 CLASS_NUMBER + 1
    e. 替换 Nano/ 文件夹中的三个文件
    f. 重新编译项目
    g. 测试每个动作，确认 LCD 显示正确的类别名称

  📋 快速参考模板

  创建一个文件 class_mapping_template.txt 保存这个模板，方便以后修改：

  /* nanoai.c 中的类别映射模板 */
  /* 修改这里以适配新的 NanoEdge AI 模型 */

  const char *id2class[CLASS_NUMBER + 1] = {
      "unknown",        // 索引0：必须是 unknown
      "class_name_1",   // 索引1：第1个类别
      "class_name_2",   // 索引2：第2个类别
      "class_name_3",   // 索引3：第3个类别
      // ... 添加更多类别，总数 = CLASS_NUMBER
  };

  /*
   * 注意事项：
   * 1. 数组总长度必须是 CLASS_NUMBER + 1
   * 2. 索引0必须是 "unknown"
   * 3. 类别名称建议使用英文，避免中文乱码
   * 4. 类别顺序必须与 NanoEdge AI Studio 中一致
   */

  💡 小技巧

  1. 保持英文名称：类别名称建议用英文，LCD 显示会更稳定
  2. 名称长度：建议不超过10个字符，避免 LCD 显示不全
  3. 备份配置：每次更换模型时，保存一份 id2class 配置，方便回退
  4. 测试所有类别：更换模型后，测试每个动作，确认识别和显示都正确

  这样设计的好处是，无论模型有多少个类别，你只需要修改一个地方（nanoai.c 中的数组），其他代码会自动适配！
~~~~
