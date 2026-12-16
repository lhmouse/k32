// This file is part of k32.
// Copyright (C) 2024-2026 LH_Mouse. All wrongs reserved.

#include "../../xprecompiled.hpp"
#define K32_FRIENDS_A40BD99F_5E7D_486F_A905_656CBDBE52AB_
#include "chat_message.hpp"
namespace k32 {

const Chat_Message Chat_Message::null;

Chat_Message::
~Chat_Message()
  {
  }

void
Chat_Message::
parse_from_string(const cow_string& str)
  {
    ::taxon::Value temp_value;
    POSEIDON_CHECK(temp_value.parse(str));
    ::taxon::V_object root = temp_value.as_object();
    temp_value.clear();

    this->timestamp = root.at(&"timestamp").as_time();
    this->raw_payload = root.at(&"raw_payload").as_string();
  }

cow_string
Chat_Message::
serialize_to_string()
  const
  {
    ::taxon::V_object root;

    root.try_emplace(&"timestamp", this->timestamp);
    root.try_emplace(&"raw_payload", this->raw_payload);

    return ::taxon::Value(root).to_string();
  }

}  // namespace k32
