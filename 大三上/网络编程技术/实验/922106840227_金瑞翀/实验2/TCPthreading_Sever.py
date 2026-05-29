import socket
import threading
import time

# 存储所有客户端的信息
clients = {}
clients_lock = threading.Lock()
max_concurrent_clients = 0  # 最大并发连接数
lock = threading.Lock()  # 用于同步最大并发统计

# 处理每个客户端的线程函数（用于一对多模式）
def handle_client(client_socket, client_address):
    global max_concurrent_clients
    with clients_lock:
        clients[client_address] = client_socket  # 添加到客户端列表
        # 更新最大并发连接数
        with lock:
            current_clients = len(clients)
            if current_clients > max_concurrent_clients:
                max_concurrent_clients = current_clients

    print(f"[新连接] {client_address} 已连接 (当前连接数: {len(clients)})")
    try:
        while True:
            # 接收客户端数据
            start_time = time.time()
            data = client_socket.recv(1024)
            if not data:
                print(f"[断开] {client_address} 已断开连接")
                break
            end_time = time.time()
            latency = end_time - start_time
            print(f"[{client_address}] 接收: {data.decode('utf-8')} (延迟: {latency:.4f} 秒)")
            # 回送数据给客户端
            client_socket.sendall(f"服务端已接收: {data.decode('utf-8')}".encode('utf-8'))
    except Exception as e:
        print(f"[错误] {client_address}: {e}")
    finally:
        # 客户端断开后清理资源
        with clients_lock:
            if client_address in clients:
                del clients[client_address]
        print(f"[断开] {client_address} 连接关闭 (当前连接数: {len(clients)})")
        client_socket.close()

# 广播消息功能
def broadcast_message(message):
    with clients_lock:
        print(f"[广播] 正在广播消息：{message}")
        for client_address, client_socket in clients.items():
            try:
                client_socket.sendall(f"[广播] {message}".encode('utf-8'))
            except Exception as e:
                print(f"[错误] 无法向 {client_address} 发送广播消息：{e}")

# 服务端启动函数
def start_server(host='127.0.0.1', port=12345):
    # 选择运行模式
    mode = input("请选择运行模式（1: 一对多，2: 一对一）：").strip()
    if mode == '1':
        print("[模式] 一对多模式启动")
        start_server_one_to_many(host, port)
    elif mode == '2':
        print("[模式] 一对一模式启动")
        start_server_one_to_one(host, port)
    else:
        print("[错误] 无效模式选择，程序退出")
        return

# 一对多模式：使用多线程处理多个客户端连接
def start_server_one_to_many(host, port):
    global max_concurrent_clients
    max_concurrent_clients = 0  # 重置最大并发计数

    server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server_socket.bind((host, port))
    server_socket.listen(5)
    print(f"[启动] 服务端正在监听 {host}:{port}")

    # 启动管理员控制台线程
    console_thread = threading.Thread(target=admin_console, daemon=True)
    console_thread.start()

    while True:
        client_socket, client_address = server_socket.accept()
        print(f"[连接请求] 收到来自 {client_address} 的连接")
        thread = threading.Thread(target=handle_client, args=(client_socket, client_address))
        thread.start()

# 一对一模式：一次只处理一个客户端连接
def start_server_one_to_one(host, port):
    server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server_socket.bind((host, port))
    server_socket.listen(1)  # 限制为一个客户端连接
    print(f"[启动] 服务端正在监听 {host}:{port} (一对一模式)")

    while True:
        client_socket, client_address = server_socket.accept()
        print(f"[连接请求] 收到来自 {client_address} 的连接")
        handle_one_to_one(client_socket, client_address)

# 管理员控制台功能
def admin_console():
    while True:
        command = input("[控制台] 输入指令（broadcast <消息> 或 exit）：").strip()
        if command.startswith("broadcast"):
            _, message = command.split(" ", 1)
            broadcast_message(message)
        elif command == "exit":
            print("[控制台] 管理员退出控制台，服务器继续运行")
            break
        else:
            print("[控制台] 无效指令，请重试")

# 一对一模式的客户端处理（保持不变）
def handle_one_to_one(client_socket, client_address):
    print(f"[新连接] {client_address} 已连接")
    try:
        while True:
            start_time = time.time()
            data = client_socket.recv(1024)
            if not data:
                print(f"[断开] {client_address} 已断开连接")
                break
            end_time = time.time()
            latency = end_time - start_time
            print(f"[{client_address}] 接收: {data.decode('utf-8')} (延迟: {latency:.4f} 秒)")
            client_socket.sendall(f"服务端已接收: {data.decode('utf-8')}".encode('utf-8'))
    except Exception as e:
        print(f"[错误] {client_address}: {e}")
    finally:
        print(f"[断开] {client_address} 连接关闭")
        client_socket.close()

if __name__ == "__main__":
    start_server()
