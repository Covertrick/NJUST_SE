import socket
import threading
import time

# 定义超时时间
TIMEOUT = 2  # 超时 2 秒
MAX_RETRIES = 5  # 最大重试次数

# 定义 UDP 服务器函数
def udp_echo_server(host='127.0.0.1', port=12345):
    # 创建 UDP Socket
    server_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    
    # 绑定 IP 和端口
    server_socket.bind((host, port))
    print(f"服务器已启动，监听地址：{host}:{port}")
    
    # 维护接收的消息序列号
    received_seq_nums = set()

    while True:
        try:
            # 接收客户端消息
            data, client_address = server_socket.recvfrom(1024)  # 每次接收1024字节
            message = data.decode()

            # 解析消息，假设消息格式为：序列号|消息内容
            try:
                seq_num, payload = message.split('|', 1)
                seq_num = int(seq_num)
            except ValueError:
                print(f"收到格式错误的消息：{message}")
                continue

            # 检查是否已处理过此序列号
            if seq_num in received_seq_nums:
                print(f"已收到重复的消息序列号 {seq_num}，忽略消息")
            else:
                print(f"收到来自 {client_address} 的消息：{payload}，序列号：{seq_num}")
                received_seq_nums.add(seq_num)  # 标记该序列号已接收

            # 返回 ACK
            ack_message = f"ACK|{seq_num}"
            server_socket.sendto(ack_message.encode(), client_address)
            print(f"已发送 ACK：{seq_num} 到 {client_address}")

        except KeyboardInterrupt:
            print("服务器已手动关闭")
            break
        except Exception as e:
            print(f"服务器发生错误：{e}")
            break

    # 关闭服务器
    server_socket.close()


# 定义 UDP 客户端函数
def udp_client(server_host='127.0.0.1', server_port=12345):
    # 创建 UDP Socket
    client_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    client_socket.settimeout(TIMEOUT)  # 设置超时时间

    print("输入消息后按回车发送，输入 'exit' 退出程序。")

    # 初始化消息序列号
    seq_num = 0

    while True:
        try:
            # 从用户输入获取消息
            message = input("请输入消息：")
            if message == 'exit':
                print("客户端已退出")
                break

            # 构造带序列号的消息
            full_message = f"{seq_num}|{message}"

            # 重试机制
            retries = 0
            while retries < MAX_RETRIES:
                # 发送消息到服务器
                client_socket.sendto(full_message.encode(), (server_host, server_port))
                print(f"发送消息：{full_message}，等待 ACK...")

                try:
                    # 等待接收服务器的 ACK
                    ack_data, _ = client_socket.recvfrom(1024)
                    ack_message = ack_data.decode()

                    # 检查 ACK 格式，假设格式为：ACK|序列号
                    if ack_message.startswith("ACK|"):
                        ack_seq_num = int(ack_message.split('|')[1])
                        if ack_seq_num == seq_num:
                            print(f"收到服务器的 ACK：{ack_seq_num}")
                            break
                    else:
                        print(f"收到无效的 ACK：{ack_message}")
                except socket.timeout:
                    retries += 1
                    print(f"未收到 ACK，重试 {retries}/{MAX_RETRIES} 次...")

            if retries == MAX_RETRIES:
                print("发送失败，服务器未响应")
                break

            # 如果成功收到 ACK，增加序列号
            seq_num += 1

        except Exception as e:
            print(f"客户端发生错误：{e}")
            break

    # 关闭客户端
    client_socket.close()


if __name__ == "__main__":
    # 创建线程：一个运行服务器，一个运行客户端
    server_thread = threading.Thread(target=udp_echo_server, args=('127.0.0.1', 12345))
    client_thread = threading.Thread(target=udp_client, args=('127.0.0.1', 12345))

    # 启动线程
    server_thread.start()
    client_thread.start()

    # 等待线程结束
    server_thread.join()
    client_thread.join()

    print("程序已退出")
