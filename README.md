# LIVE VOCAL PRO — Windows Buildable MVP

Đây là bộ khung project có thể build trên Windows gồm:

- Electron desktop shell.
- YouTube thật bằng `WebContentsView`, không dùng ảnh mẫu và không cần ô dán link.
- Native C++/JUCE audio engine chạy bằng tiến trình riêng.
- IPC dạng JSON qua stdin/stdout.
- DSP thật ở mức MVP: input gain, high-pass, compressor, reverb, master gain.
- Quét plugin VST3 trong thư mục VST3 mặc định của Windows.
- UI 1600×900, DSP chạy ẩn.
- Cấu hình đóng gói NSIS bằng electron-builder.

## Phạm vi hiện tại

Bộ này là **MVP buildable**, không phải bản thương mại hoàn chỉnh.

Đã có:
- Microphone input/output qua JUCE AudioDeviceManager.
- DSP callback thời gian thực.
- WebContentsView mở YouTube thật.
- Điều khiển DSP từ Electron.
- VST3 scanning.
- Windows installer config.

Chưa hoàn thiện:
- WASAPI process-specific loopback cho riêng tiến trình YouTube.
- Trộn YouTube audio vào ASIO master.
- Load/process/reorder plugin VST3 thật trong audio graph.
- Pitch correction chuyên nghiệp.
- De-Esser, delay bus, ducking và preset đầy đủ.
- Crash isolation cho plugin.
- Audio device settings UI hoàn chỉnh.

Các phần này cần phát triển tiếp và kiểm thử trực tiếp trên máy Windows có sound card/ASIO.

## Yêu cầu

- Windows 10/11 x64.
- Visual Studio 2022 với workload **Desktop development with C++**.
- CMake 3.22 trở lên.
- Node.js 20 hoặc 22 LTS.
- Git.
- JUCE 8.
- ASIO SDK nếu muốn bật ASIO theo giấy phép Steinberg.

## 1. Chuẩn bị JUCE

Tải hoặc clone JUCE vào:

```text
native/JUCE
```

Ví dụ:

```powershell
git clone https://github.com/juce-framework/JUCE.git native/JUCE
```

## 2. Cài thư viện Electron

Mở PowerShell tại thư mục project:

```powershell
npm install
```

## 3. Build native C++

```powershell
npm run build:native
```

File mong đợi:

```text
native\build\LiveVocalNative_artefacts\Release\LiveVocalNative.exe
```

## 4. Chạy thử

```powershell
npm run dev
```

Khi ứng dụng mở:
- Trung tâm là trang YouTube thật.
- Native DSP tự khởi động.
- Dòng trạng thái chuyển xanh khi native engine sẵn sàng.
- Vặn Input Gain/Master Gain sẽ gửi lệnh thật sang C++.
- `SCAN VST3` sẽ quét thư mục VST3 mặc định.

## 4.1 Smoke test checklist

A short smoke-test checklist is available at the workspace root:

- `SMOKE_TEST_CHECKLIST.md`

For an automated local smoke test, run:

```powershell
cd LIVE-VOCAL-PRO-Windows
npm run smoke-test
```

This performs:
- dependency install verification
- native engine build
- `npm audit` validation
- native DSP command flow verification
- a basic Electron launch check

## 5. Đóng gói installer

```powershell
npm run dist
```

Installer nằm trong:

```text
dist\
```

## Lưu ý ASIO

`JUCE_ASIO=1` đã bật trong CMake. Tùy phiên bản JUCE và yêu cầu giấy phép, bạn có thể cần đặt ASIO SDK đúng vị trí theo hướng dẫn của JUCE/Steinberg.

Nếu chưa cấu hình ASIO SDK, hãy tạm đổi:

```cmake
JUCE_ASIO=1
```

thành:

```cmake
JUCE_ASIO=0
```

để kiểm tra bằng WASAPI trước.

## Bước phát triển kế tiếp

1. Thêm Windows Application Loopback Capture theo PID/process tree của Electron.
2. Đưa dữ liệu loopback qua lock-free ring buffer.
3. Resample và drift correction giữa WASAPI/ASIO.
4. Trộn Music Bus + Vocal Bus.
5. Tạo `AudioProcessorGraph` để load và xử lý VST3 thật.
6. Thêm Audio Settings UI để chọn ASIO input/output, sample rate và buffer.

## Bản sửa giao diện và Audio Settings

Bản này đã sửa:

- Khôi phục VST3 Plugin Manager thành khung lớn, có vùng danh sách cuộn.
- Footer không còn che Mic Input hoặc thiết bị âm thanh.
- Audio Settings mở thành cửa sổ riêng và tạm ẩn WebContentsView YouTube để không bị che modal.
- Liệt kê riêng thiết bị Input và Output theo từng driver.
- Apply/Refresh/Test Audio nối thật với native JUCE qua IPC.
- Lưu và khôi phục thiết bị, sample rate và buffer.
- Phân biệt rõ “máy chưa có VST3” với “native DSP chưa chạy”.
- Khóa ghi JSON stdout bằng mutex để tránh IPC bị lỗi do hai luồng ghi chồng nhau.

Sau khi giải nén, chạy đúng 3 lệnh tại thư mục có `package.json`:

```powershell
npm install
npm run build:native
npm run dev
```
