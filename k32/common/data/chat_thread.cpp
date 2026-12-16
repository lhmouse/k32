// This file is part of k32.
// Copyright (C) 2024-2026 LH_Mouse. All wrongs reserved.

#include "../../xprecompiled.hpp"
#define K32_FRIENDS_A40BD99F_5E7D_486F_A905_656CBDBE52AB_
#include "chat_thread.hpp"
namespace k32 {

const Chat_Thread Chat_Thread::null;

Chat_Thread::
~Chat_Thread()
  {
  }

void
Chat_Thread::
parse_from_string(const cow_string& str)
  {
    ::taxon::Value temp_value;
    POSEIDON_CHECK(temp_value.parse(str));
    ::taxon::V_object root = temp_value.as_object();
    temp_value.clear();

    this->thread_key = root.at(&"thread_key").as_string();
    this->update_time = root.at(&"update_time").as_time();

    this->messages.clear();
    for(const auto& r : root.at(&"messages").as_array()) {
      auto& msg = this->messages.emplace_back();
      msg.timestamp = r.as_object().at(&"timestamp").as_time();
      msg.raw_payload = r.as_object().at(&"raw_payload").as_string();
    }
  }

cow_string
Chat_Thread::
serialize_to_string() const
  {
    ::taxon::V_object root;

    root.try_emplace(&"thread_key", this->thread_key);
    root.try_emplace(&"update_time", this->update_time);

    auto pa = &(root.open(&"messages").open_array());
    for(const auto& msg : this->messages) {
      auto& sub = pa->emplace_back().open_object();
      sub.try_emplace(&"timestamp", msg.timestamp);
      sub.try_emplace(&"raw_payload", msg.raw_payload);
    }

    return ::taxon::Value(root).to_string();
  }

}  // namespace k32
