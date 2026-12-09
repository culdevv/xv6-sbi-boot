// Khóa loại trừ tương hỗ, bảo đảm chỉ một hart được vào vùng tới hạn tại một thời điểm.
// Bất biến: locked biểu thị trạng thái khóa và được truy cập nguyên tử khi lấy/nhả khóa.
// cpu lưu hart đang giữ khóa, phục vụ kiểm tra quyền sở hữu và gỡ lỗi.
struct spinlock {
  uint locked; // Trạng thái khóa: 0 là đang mở, 1 là đang được giữ.

  // Thông tin phục vụ kiểm tra và gỡ lỗi.
  char *name;      // Tên của khóa.
  struct cpu *cpu; // Hart đang giữ khóa.
};
