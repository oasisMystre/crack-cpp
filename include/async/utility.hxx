#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

class CancellationToken
    : public std::enable_shared_from_this<CancellationToken> {
private:
  std::atomic<bool> cancelled{false};

  std::mutex lock;

  std::optional<std::weak_ptr<CancellationToken>> parent;
  std::vector<std::shared_ptr<CancellationToken>> children;

  explicit CancellationToken(
      std::optional<std::weak_ptr<CancellationToken>> parent);

  void remove_child(const CancellationToken *child);

public:
  static std::shared_ptr<CancellationToken> create();

  void cancel();
  bool is_cancelled() const;

  std::shared_ptr<CancellationToken> child();
};
