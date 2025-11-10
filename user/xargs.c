#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/param.h" // Chứa MAXARG (số lượng đối số tối đa)
int main(int argc, char *argv[]) {
  char *new_argv[MAXARG]; // Mảng chứa các đối số cho lệnh exec [cite: 275]
  char line_buf[512];     // Buffer để đọc từng dòng từ stdin
  int i;
  int arg_count = 0;      // Số lượng đối số cơ sở

  // 1. Sao chép các đối số của xargs (trừ chính "xargs")
  // sang mảng new_argv [cite: 279-281]
  // Ví dụ: xargs echo hello
  // argc = 3, argv = {"xargs", "echo", "hello"}
  // new_argv sẽ là {"echo", "hello", ..., ...}
  for (i = 1; i < argc; i++) {
    new_argv[arg_count++] = argv[i];
  }

  // 2. Vòng lặp đọc từng dòng từ stdin [cite: 285, 289]
  char c;
  int pos = 0;
  while (read(0, &c, 1) > 0) { // Đọc từng ký tự [cite: 285]
    if (c == '\n') { // Gặp ký tự xuống dòng, kết thúc 1 đối số [cite: 290]
      line_buf[pos] = '\0'; // Kết thúc chuỗi

      // 3. Thêm đối số từ stdin vào mảng new_argv
      new_argv[arg_count] = line_buf;
      
      // 4. Đặt NULL ở cuối mảng đối số (theo yêu cầu của exec)
      new_argv[arg_count + 1] = 0;

      // 5. Fork và Exec
      if (fork() == 0) {
        // Tiến trình con [cite: 291]
        exec(new_argv[0], new_argv); // [cite: 293]
        // Nếu exec thất bại, nó sẽ chạy tiếp xuống đây
        fprintf(2, "xargs: exec failed\n");
        exit(1);
      } else {
        // Tiến trình cha [cite: 295]
        wait(0); // Đợi con thực thi xong [cite: 296]
      }

      // 6. Reset buffer dòng
      pos = 0;
    } else {
      // Nếu không phải '\n', tiếp tục thêm vào buffer
      line_buf[pos++] = c;
    }
  }

  // Xử lý dòng cuối cùng nếu nó không kết thúc bằng '\n'
  if(pos > 0) {
      line_buf[pos] = '\0';
      new_argv[arg_count] = line_buf;
      new_argv[arg_count + 1] = 0;
      if (fork() == 0) {
        exec(new_argv[0], new_argv);
        fprintf(2, "xargs: exec failed\n");
        exit(1);
      } else {
        wait(0);
      }
  }

  exit(0);
}