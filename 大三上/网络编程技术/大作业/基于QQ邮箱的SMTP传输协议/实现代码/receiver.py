import os
import socket

eml_address="D:\zhuomian\网络编程"
def handle_client(client_socket):
    # 发送220服务就绪响应
    client_socket.sendall(b"220 SMTP Server Ready\r\n")

    # 接收并处理客户端的命令
    while True:
        data = client_socket.recv(1024).decode('utf-8').strip()
        if not data:
            break

        print(f"Received: {data}")

        if data.startswith("HELO"):
            # 发送250 Hello响应
            response = f"250 Hello {data.split(' ')[1]}\r\n"
            client_socket.sendall(response.encode('utf-8'))

        elif data.startswith("MAIL FROM"):
            # 发送250 OK响应
            response = "250 OK\r\n"
            client_socket.sendall(response.encode('utf-8'))

        elif data.startswith("RCPT TO"):
            # 发送250 OK响应（或根据需要进行其他处理）
            response = "250 OK\r\n"
            client_socket.sendall(response.encode('utf-8'))

        elif data.upper() == "DATA":
            # 发送354 Start mail input; end with <CRLF>.<CRLF>
            response = "354 Start mail input; end with <CRLF>.<CRLF>\r\n"
            client_socket.sendall(response.encode('utf-8'))
            print("--------------------------------------------------------")
            print("以下为邮件内容：")
            # 接收邮件内容（此处简单处理，不实际存储邮件）
            while True:
                data_chunk = client_socket.recv(1024).decode('utf-8')
                if data_chunk == "\r\n.\r\n":
                    print("--------------------------------------------------------")
                    print(f'eml文件保存在:{filename}')
                    break
                else:
                    print(data_chunk)
                    import uuid
                    filename = os.path.join(eml_address, f'{uuid.uuid4()}.eml')
                    with open(filename, 'w') as f:
                        f.write(data_chunk)

            # 发送250 OK响应，表示邮件接收完成
            response = "250 OK\r\n"
            client_socket.sendall(response.encode('utf-8'))

        elif data.upper() == "QUIT":
            # 发送221 Service closing transmission channel响应，并关闭连接
            response = "221 Service closing transmission channel\r\n"
            client_socket.sendall(response.encode('utf-8'))
            client_socket.close()
            break



        else:
            # 对于未识别的命令，发送500或502错误响应
            response = "500 Syntax error, command unrecognized\r\n"
            client_socket.sendall(response.encode('utf-8'))



def start_smtp_server(host='localhost', port=2525):
    server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server_socket.bind((host, port))
    server_socket.listen(5)
    print(f"SMTP server listening on {host}:{port}")

    while True:
        client_socket, addr = server_socket.accept()
        print(f"Accepted connection from {addr}")
        handle_client(client_socket)

if __name__ == "__main__":
    start_smtp_server()