import socket
import threading

# 存储所有客户端的线程和套接字
clients = {}

# 单个客户端连接函数
def client_thread(server_ip, server_port, client_id):
    client_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    try:
        client_socket.connect((server_ip, server_port))
        print(f"[客户端 {client_id}] 已连接到服务器 {server_ip}:{server_port}")
        clients[client_id] = client_socket  # 存储客户端套接字

        while True:
            # 接收服务器的回传数据
            response = client_socket.recv(1024)
            if not response:
                break
            print(f"[服务器 -> 客户端 {client_id}] {response.decode('utf-8')}")

    except Exception as e:
        print(f"[客户端 {client_id}] 出现错误: {e}")
    finally:
        if client_id in clients:
            del clients[client_id]
        client_socket.close()

# 创建多个客户端线程
def start_multiple_clients(server_ip='127.0.0.1', server_port=12345, num_clients=2):
    threads = []
    for i in range(num_clients):
        # 为每个客户端启动一个线程
        thread = threading.Thread(target=client_thread, args=(server_ip, server_port, i + 1))
        threads.append(thread)
        thread.start()

    # 启动一个控制台，动态切换客户端发送消息
    while True:
        # 显示所有可用的客户端
        print("\n当前可用的客户端:")
        for client_id in list(clients.keys()):  # 创建字典键的快照
            print(f"- 客户端 {client_id}")

        # 选择客户端
        try:
            selected_client = int(input("选择一个客户端发送消息 (输入 0 退出): "))
            if selected_client == 0:
                print("程序即将退出...")
                break
            if selected_client not in clients:
                print("无效的客户端编号，请重试。")
                continue

            # 给选中的客户端发送消息
            message = input(f"[客户端 {selected_client}] 输入消息 (输入'exit'关闭客户端): ")
            if message.lower() == 'exit':
                clients[selected_client].close()
                print(f"[客户端 {selected_client}] 已断开连接")
                del clients[selected_client]
            else:
                clients[selected_client].sendall(message.encode('utf-8'))

        except ValueError:
            print("请输入有效的客户端编号！")

    # 等待所有客户端线程结束
    for thread in threads:
        thread.join()

if __name__ == "__main__":
    # 设置服务器地址和端口号
    server_ip = '127.0.0.1'
    server_port = 12345
    # 启动多个客户端线程
    num_clients = int(input("请输入客户端数量: "))
    start_multiple_clients(server_ip, server_port, num_clients)
