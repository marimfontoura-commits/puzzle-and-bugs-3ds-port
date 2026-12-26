// Roteiros: funções que esperam no meio (co_await wait(ms)) sem parar o jogo. Servem para as sequências
// animadas, como uma travessia. Apagar um roteiro no meio cancela tudo o que ele ainda faria.
#pragma once
#include <coroutine>
#include <cstdlib>
#include <utility>
#include <vector>

extern double now;  // o relógio do jogo, em milissegundos

struct Script {
  struct promise_type {
    std::coroutine_handle<> next = std::noop_coroutine();
    Script get_return_object() { return Script(std::coroutine_handle<promise_type>::from_promise(*this)); }
    std::suspend_always initial_suspend() noexcept { return {}; }
    struct Last {
      bool await_ready() noexcept { return false; }
      std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> h) noexcept { return h.promise().next; }
      void await_resume() noexcept {}
    };
    Last final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { abort(); }
  };
  std::coroutine_handle<promise_type> h;
  Script() = default;
  explicit Script(std::coroutine_handle<promise_type> h) : h(h) {}
  Script(Script&& o) noexcept : h(std::exchange(o.h, nullptr)) {}
  Script& operator=(Script&& o) noexcept { if (this != &o) { stop(); h = std::exchange(o.h, nullptr); } return *this; }
  ~Script() { stop(); }
  void stop() { if (auto old = std::exchange(h, nullptr)) old.destroy(); }
  void start() { h.resume(); }
  bool running() const { return h && !h.done(); }
  // co_await em outro roteiro: roda até o fim dele e continua.
  bool await_ready() { return false; }
  std::coroutine_handle<> await_suspend(std::coroutine_handle<> me) { h.promise().next = me; return h; }
  void await_resume() {}
};

struct Wait {
  double until;
  std::coroutine_handle<> h;
  explicit Wait(double ms) : until(now + ms) {}
  Wait(const Wait&) = delete;
  ~Wait();
  bool await_ready() { return false; }
  void await_suspend(std::coroutine_handle<> me);
  void await_resume() {}
};
inline Wait wait(double ms) { return Wait(ms); }
void runScripts();  // continua os roteiros cuja espera acabou
