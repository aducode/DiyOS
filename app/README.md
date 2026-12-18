# 用户态示例应用程序

* `start.asm`：用户态程序入口，调用 `main` 并在返回后执行 `exit`。
* `echo.c`：示例程序源码。
* 编译方式：在项目根目录执行 `make app`（会自动在 `kernel/` 下构建静态运行库 `app/diycrt.a` 并链接生成 `app/target/echo`）。
