# 3516 Small System Media NPU 接入 V2.0

应用/HAP 使用原生 `OH_AI_*`，MSLite/NNRT 留在调用进程；NNRT 通过 HDI V2.1
调用无 SDK 的本地厂商代理，代理通过私有 AF_UNIX + SCM_RIGHTS 把模型/张量转发给
Media 进程内的 `InferenceServer`，由 Media 使用既有 MPP/NNIE 资源执行。

## 1. 进程与边界

```text
HAP / native OH_AI app
  OH_AI → MSLite → NNRT → HDI V2.1
    → libnnrt_device_service_2.1.z.so（仅 IPC client + memfd，NEEDED 只有 C++ 运行库/libc）
    → /data/nnrt_media.sock（AF_UNIX，SO_PEERCRED + SCM_RIGHTS）
    → /bin/media_server（由产品 launcher 启动）
        └─ libmedia_inference_service.so（InferenceServer + NnieExecutor）
             └─ MPP SYS/VB/NNIE（media_server 已初始化，服务不再 init/exit）
```

- 应用进程不加载 `libmpi/libnnie/libsdk/libhi_osal`。
- Media 服务不做前后处理、不解析 LiteGraph、不链接 MSLite/NNRT/HDI。
- HDI V2.1 IDL、OH_AI API、NNRT V5.1 中间层均未改。

## 2. 代码位置

| 位置 | 内容 |
|---|---|
| `device/soc/hisilicon/common/hal/ai/nnrt_lite/{nnrt_service,inference_common}/` | HDI V2.1 本地代理：`nnrt_device_service`、`prepared_model_service`、`inference_client`、`inference_protocol.h` |
| `vendor/hisilicon/hispark_taurus_linux/media_inference/` | 仅产品 launcher；`InferenceServer`、`NnieExecutor`、协议均在 `device/soc/hisilicon/common/hal/ai/nnrt_lite/` |
| `device/soc/hisilicon/common/hal/ai/nnrt_lite/platform/hi3516dv300/nnie_executor.*` | 3516 NNIE：WK 加载/ParamInit/Forward/Query/量化/卸载 |
| `device/soc/hisilicon/common/hal/ai/nnrt_lite/platform/hi3516dv300/msl2_wk.h` | MSL2 容器内嵌 WK 提取（兼容直接喂 `.ms`） |
| `device/soc/hisilicon/common/hal/ai/nnrt_lite/platform/hi3516dv300/nnie_proc_compat.c` | `/proc/umap` 已存在时复用，避免 media_server 二次注册冲突 |

## 3. 构建

本目录的产品 launcher 目标由 `media_inference/BUILD.gn` 定义（不是 `media_inference`）；
本目录只有 `BUILD.gn`、`platform/` 下的 launcher 源文件和本 README，
`InferenceServer`、`NnieExecutor` 与协议实现位于
`device/soc/hisilicon/common/hal/ai/nnrt_lite/`。launcher 安装到 `/bin/`，
`init.cfg` 的 `media_server` `path` 指向它；公共库由独立的 `nnrt_lite` part 构建。

## 4. 使用方法

```sh
# OH_AI 应用
/usr/bin/benchmark --modelFile=/storage/data/voc10_3516_official.ms \
  --device=NNRT --loopCount=1 --warmUpLoopCount=0 --nnrtPerformanceMode=0
```

- 必须显式 `--nnrtPerformanceMode=0`；默认 3 会让 `NNCompiler::SetPerformance` 失败。
- Media 日志：`/data/nnrt_media.log`。
- 服务 socket：`/data/nnrt_media.sock`（存在 `media` 组时 root:media 0660；否则 0666，由 SO_PEERCRED 白名单把关）。

## 5. 约束与限制

1. **HAP 权限**：socket 在存在 `media` 组时 `chown root:media` 并 `chmod 0660`，否则回退 `0666`；连接由 SO_PEERCRED + `NNRT_ALLOWED_UIDS` 白名单校验（默认 0/101/10000/10001）。
2. **LiteSptr 生命周期**：Small System `HDI_CPP_LITE` 的 `sptr` 是 no-op deleter，`PreparedModel` 析构不会自动发 UNLOAD；当前由连接关闭回收，长连接内反复建/删模型需要显式会话上限/回收策略。
3. **协议范围**：`inference_protocol.h` 支持 LOAD/RUN/UNLOAD/QUERY，最多 16 Tensor，单次 4 MiB 上限。
4. **Media 服务日志**：写 `/data/nnrt_media.log`，不写控制台。

## 6. 关键约束

- 不在应用进程加载/初始化厂商 SDK；不在 Media 进程加载 MSLite/NNRT。
- 不在 Media 做 JPEG/WAV、Resize/Letterbox、VAD/3A、Mel、NMS/CTC/DTW。
- 不修改公共 HDI IDL/OH_AI API；不新增独立常驻进程；不改公共 Media/Camera/Audio 源码。
- 模型 Blob 是唯一模型输入；协议不携带模型路径、前后处理参数、计时字段。
