// This file is part of k32.
// Copyright (C) 2024-2026 LH_Mouse. All wrongs reserved.

#include "../../xprecompiled.hpp"
#define K32_FRIENDS_C84621A4_4E68_11F0_BA96_5254005015D2_
#include "http_requestor.hpp"
#include <poseidon/easy/easy_http_client.hpp>
#include <poseidon/easy/easy_https_client.hpp>
#include <deque>
namespace k32 {
namespace {

struct Connection_to_Host
  {
    wkptr<::poseidon::HTTP_Client_Session> weak_http_session;
    wkptr<::poseidon::HTTPS_Client_Session> weak_https_session;
    ::std::deque<wkptr<HTTP_Future>> request_queue;
  };

struct Implementation
  {
    ::poseidon::Easy_HTTP_Client http_client;
    ::poseidon::Easy_HTTPS_Client https_client;
    cow_dictionary<Connection_to_Host> connections_by_host;
  };

void
do_set_single_response(const shptr<Implementation>& impl, const cow_string& default_host,
      ::poseidon::HTTP_Response_Headers&& http_resp, linear_buffer&& data)
  {
    if(http_resp.status <= 199)
      return;

    auto& conn = impl->connections_by_host.open(default_host);
    if(conn.request_queue.empty())
      return;

    auto req = conn.request_queue.front().lock();
    conn.request_queue.pop_front();

    if(!req)
      return;

    for(const auto& r : http_resp.headers)
      if(r.first == "Content-Type")
        req->mf_resp_content_type() = r.second.as_string();

    req->mf_resp_status_code() = http_resp.status;
    req->mf_resp_payload().assign(data.begin(), data.end());
    req->mf_abstract_future_complete();
  }

void
do_remove_connection(const shptr<Implementation>& impl, const cow_string& default_host)
  {
    Connection_to_Host conn;
    impl->connections_by_host.find_and_erase(conn, default_host);

    while(!conn.request_queue.empty()) {
      auto req = conn.request_queue.front().lock();
      conn.request_queue.pop_front();

      if(!req)
        continue;

      req->mf_resp_status_code() = 0;
      req->mf_abstract_future_complete();
    }
  }

void
do_http_callback(const shptr<Implementation>& impl,
      const shptr<::poseidon::HTTP_Client_Session>& session, ::poseidon::Abstract_Fiber& /*fiber*/,
      ::poseidon::Easy_HTTP_Client::Event_Type event,
      ::poseidon::HTTP_Response_Headers&& http_resp, linear_buffer&& data)
  {
    switch(event) {
      case ::poseidon::Easy_HTTP_Client::event_open:
        POSEIDON_LOG_INFO(("Connected to `http://$1`"), session->http_default_host());
        break;

      case ::poseidon::Easy_HTTP_Client::event_response:
        do_set_single_response(impl, session->http_default_host(), move(http_resp), move(data));
        break;

      case ::poseidon::Easy_HTTP_Client::event_close:
        do_remove_connection(impl, session->http_default_host());
        POSEIDON_LOG_INFO(("Disconnected from `http://$1`"), session->http_default_host());
        break;
    }
  }

void
do_https_callback(const shptr<Implementation>& impl,
      const shptr<::poseidon::HTTPS_Client_Session>& session, ::poseidon::Abstract_Fiber& /*fiber*/,
      ::poseidon::Easy_HTTPS_Client::Event_Type event,
      ::poseidon::HTTP_Response_Headers&& http_resp, linear_buffer&& data)
  {
    switch(event) {
      case ::poseidon::Easy_HTTPS_Client::event_open:
        POSEIDON_LOG_INFO(("Connected to `https://$1`"), session->https_default_host());
        break;

      case ::poseidon::Easy_HTTPS_Client::event_response:
        do_set_single_response(impl, session->https_default_host(), move(http_resp), move(data));
        break;

      case ::poseidon::Easy_HTTPS_Client::event_close:
        do_remove_connection(impl, session->https_default_host());
        POSEIDON_LOG_INFO(("Disconnected from `https://$1`"), session->https_default_host());
        break;
    }
  }

}  // namespace

POSEIDON_HIDDEN_X_STRUCT(HTTP_Requestor,
    Implementation);

HTTP_Requestor::
HTTP_Requestor()
  {
  }

HTTP_Requestor::
~HTTP_Requestor()
  {
  }

void
HTTP_Requestor::
enqueue_weak(const shptr<HTTP_Future>& req)
  {
    if(!this->m_impl)
      this->m_impl = new_sh<X_Implementation>();

    if(!req)
      POSEIDON_THROW(("Null request pointer"));

    // Determine the protocol.
    const auto& uri = req->request_uri();
    size_t scheme_len = 0;
    bool is_plaintext = false;

    if(uri.starts_with("http://")) {
      scheme_len = 7;
      is_plaintext = true;
    }
    else if(uri.starts_with("https://")) {
      scheme_len = 8;
      is_plaintext = false;
    }
    else
      POSEIDON_THROW(("Invalid HTTP request URI `$1`"), uri);

    // Parse the part after the scheme. Note the return value is the number of
    // characters consumed from `scheme_len`, not from the beginning.
    ::poseidon::Network_Reference net_ref;
    if(::poseidon::parse_network_reference(net_ref,
            ::poseidon::snview(uri.data() + scheme_len, uri.size() - scheme_len))
          != uri.size() - scheme_len)
      POSEIDON_THROW(("Invalid HTTP request URI `$1`"), uri);

    if(net_ref.port.n == 0)
      net_ref.port_num = static_cast<uint16_t>(is_plaintext ? 80 : 443);

    // Compose the request message.
    ::poseidon::HTTP_Request_Headers http_req;
    http_req.method = ::poseidon::http_method_GET;
    http_req.raw_host = cow_string(net_ref.host);
    http_req.port = net_ref.port_num;
    http_req.is_ssl = !is_plaintext;
    http_req.raw_path = cow_string(net_ref.path);
    http_req.raw_query = cow_string(net_ref.query);
    http_req.headers.emplace_back(&"Connection", &"keep-alive");

    if(!req->request_payload().empty()) {
      http_req.method = ::poseidon::http_method_POST;
      if(!req->request_content_type().empty())
        http_req.headers.emplace_back(&"Content-Type", req->request_content_type());
    }

    // Allocate a connection. `host` shall contain the authority only, without
    // any path or query, as `connect()` rejects them and the same string is
    // reported by `http_default_host()` in callbacks.
    shptr<::poseidon::HTTP_Client_Session> http_session;
    shptr<::poseidon::HTTPS_Client_Session> https_session;

    auto host = uri.substr(scheme_len, uri.find_of(scheme_len, "/?#") - scheme_len);
    auto& conn = this->m_impl->connections_by_host.open(host);
    if(is_plaintext) {
      http_session = conn.weak_http_session.lock();
      if(!http_session) {
        http_session = this->m_impl->http_client.connect(host, bindw(this->m_impl, do_http_callback));
        conn.weak_http_session = http_session;
        POSEIDON_LOG_INFO(("Connecting to `http://$1`"), host);
      }
    }
    else {
      https_session = conn.weak_https_session.lock();
      if(!https_session) {
        https_session = this->m_impl->https_client.connect(host, bindw(this->m_impl, do_https_callback));
        conn.weak_https_session = https_session;
        POSEIDON_LOG_INFO(("Connecting to `https://$1`"), host);
      }
    }

    // Add this future to the waiting list.
    conn.request_queue.emplace_back(req);

    // Send the request message.
    if(http_session)
      http_session->http_request(http_req, req->request_payload());
    else
      https_session->https_request(http_req, req->request_payload());
  }

}  // namespace k32
