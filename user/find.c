#include "kernel/types.h" // Chứa các định nghĩa kiểu dữ liệu cơ bản
#include "kernel/stat.h"  // Chứa struct stat (thông tin file)
#include "user/user.h"    // Chứa các khai báo system call (open, read, write,...)
#include "kernel/fs.h"    // Chứa struct dirent (directory entry)
char* fmtname(char* path) {
  static char buf[DIRSIZ + 1];
  char* p;

  // Tìm ký tự '/' cuối cùng
  for (p = path + strlen(path); p >= path && *p != '/'; p--);
  p++; // Di chuyển con trỏ đến sau dấu '/'

  // Sao chép tên file vào buf
  if (strlen(p) >= DIRSIZ)
    return p;
  memmove(buf, p, strlen(p));
  buf[strlen(p)] = 0;
  return buf;
}
// Hàm này thực hiện logic đệ quy [cite: 231-248]
void find_recursive(char* path, char* filename) {
  char buf[512], * p;
  int fd;
  struct dirent de;
  struct stat st;

  // 1. Mở đường dẫn và lấy file descriptor
  if ((fd = open(path, 0)) < 0) {
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  // 2. Lấy thông tin (stat) của file/thư mục
  if (fstat(fd, &st) < 0) {
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  // 3. Chỉ xử lý nếu là thư mục (T_DIR)
  if (st.type != T_DIR) {
    fprintf(2, "find: %s is not a directory\n", path);
    close(fd);
    return;
  }

  // 4. Xây dựng đường dẫn cơ sở (ví dụ: "a/b" -> "a/b/")
  strcpy(buf, path);
  p = buf + strlen(buf);
  *p++ = '/'; // p bây giờ trỏ đến vị trí sau dấu '/'

  // 5. Lặp qua tất cả các entry trong thư mục [cite: 234]
  while (read(fd, &de, sizeof(de)) == sizeof(de)) {
    if (de.inum == 0) // Entry không hợp lệ [cite: 239]
      continue;

    // Bỏ qua '.' và '..' để tránh đệ quy vô hạn! [cite: 244]
    if (strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
      continue;

    // Nối tên entry vào đường dẫn: "a/b/" -> "a/b/entry_name"
    memmove(p, de.name, DIRSIZ);
    p[DIRSIZ] = 0; // Kết thúc chuỗi

    // 6. Lấy stat của entry con (dùng stat, không phải fstat)
    if (stat(buf, &st) < 0) {
      printf("find: cannot stat %s\n", buf);
      continue;
    }

    // 7. Quyết định: đệ quy hay so sánh
    if (st.type == T_DIR) {
      // Nếu là thư mục, gọi đệ quy [cite: 247]
      find_recursive(buf, filename);
    }
    else if (st.type == T_FILE) {
      // Nếu là file, so sánh tên [cite: 248]
      // Ở đây ta so sánh tên file (de.name) với filename
      if (strcmp(de.name, filename) == 0) {
        printf("%s\n", buf); // In ra đường dẫn đầy đủ
      }
    }
  }

  // 8. Đóng file descriptor
  close(fd);
}
int main(int argc, char* argv[]) {
  // find cần 2 đối số: đường dẫn và tên file. argc sẽ là 3.
  if (argc != 3) {
    fprintf(2, "Usage: find <directory> <filename>\n");
    exit(1);
  }

  // Bắt đầu tìm kiếm từ đường dẫn argv[1], tìm file tên argv[2]
  find_recursive(argv[1], argv[2]);

  exit(0);
}
