# Tản Viên — nhân vật và quái trong project

Map: `/Game/TanVien_Blockout/Maps/LV_TanVien_Cast`.

Lưu công việc và khởi động lại Editor để nạp plugin Cast. Play từ PlayerStart, bắt đầu bằng BP_Quan. Controller dùng BP_ThirdPersonPlayerController của project.

- Ngạ Quỷ: 26 actor BP_Ghoul, bố trí theo cụm trong văn phòng, hồ sơ, khu máy phát, tầng trên và rừng. Dùng BP_GhoulController.
- Xà Tinh: BP_Cobra tại đấu trường. Asset root Cobra/BP_Cobra là redirector; Blueprint actor thực tế nằm trong Cobra/Animation/BP_Cobra.
- Hân: BP_HanPlayable ở phòng camera. Asset BP_Han trong Han/SkeletalMeshes là redirector đến BP_HanPlayable; NPC không tự chiếm PlayerController.
- Quân: BP_Quan là Default Pawn.
- Lạc Hồng: BP_LH18 được spawn và possess tại điểm thức tỉnh trong phòng Kiến Lửa; Quân cũ được thay thế, trạng thái chìa/tiến trình giữ trong GameMode.

Điểm thức tỉnh hiện là tương tác E sau khi khôi phục điện. Đây là trigger thử; chưa có trận Kiến Lửa hoặc cutscene. Tương tác Hân yêu cầu đã thức tỉnh.

Đã thêm NavMeshBoundsVolume có brush thật và cấu hình Recast dynamic/rebuild on load. Khi mở map cần chờ navigation build. Điều này chưa xác nhận đầy đủ hành vi, sát thương, death handling hoặc cân bằng combat của Blueprint gốc. Một giờ vẫn là mục tiêu thiết kế, chưa đo.

Kết quả lưu/mở lại và số lượng actor: `cast_map_report.json`. Kết quả di chuyển và biến hình: `cast_runtime_qa.log`.

## Bố trí Souls — sửa trực tiếp cùng map

Không tạo level mới. Cụm văn phòng tầng trên đã được bố trí lại để Hân đứng trong phòng camera nhìn xuống khu hành lang dịch vụ vừa ra khỏi hang.

- Đi lên bậc quan sát ở cuối hành lang dịch vụ để thấy Hân qua kính. Kính có collision và nền phòng camera cao hơn; không thể đi thẳng qua.
- Lối tiếp cận thực tế: sảnh → tìm chìa → khu kỹ thuật/máy phát → gallery trên → phòng thức tỉnh → vòng phía tây → vào cửa sau phòng camera.
- Sau khi vào camera, mở S2 từ phía Hân để quay nhanh về gallery và đường bảo trì ra rừng.
- Kho chìa nay ở tầng dưới sảnh. Tuyến đi vào vẫn qua khu hồ sơ và hành lang dịch vụ dốc xuống.
- Lấy chìa rồi mở chốt phía nam kho; đi lên tháp cầu thang, mở cửa từ phía cầu thang để trở lại sảnh. Cửa trên sảnh không mở được từ phía sảnh trước đó.

Tuyến này áp dụng việc cho thấy mục tiêu trước khi tiếp cận và dùng shortcut làm phần thưởng kết nối lại nơi quen thuộc. Nguồn nghiên cứu: Valdemar Ribbing và Laban Melander, *Examining the Souls's series level design*, đặc biệt phần foreshadowing, kết nối và shortcut: https://uu.diva-portal.org/smash/get/diva2%3A935733/FULLTEXT01.pdf

Kiểm tra collision/khóa cửa trong `souls_layout_report.json` và `souls_connections.log`; kiểm tra nhặt chìa và mở shortcut trong `souls_runtime_qa.log`. Bản sao dự phòng của map trước thay đổi nằm ngoài Content, ở workspace/Backups.
