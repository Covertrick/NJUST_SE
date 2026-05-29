import random
import socket
import base64
import ssl


class My_Mail:
    def __init__(self, server="smtp.qq.com", port=587, content_type="text"):
        self.server = server
        self.port = port
        self.client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.username = ""
        self.password = ""
        self.sender = ""
        self.receivers = []
        self.data = ""
        self.type = 0
        self.attachment = []
        self.content_type = content_type

    def helo(self, helo_type="EHLO", tls_mode="off"):
        self.client.connect((self.server, self.port))
        recv = self.client.recv(1024).decode()
        if recv[:3] != '220':
            raise Exception('连接失败')
        helo_command = helo_type + ' 666\r\n'
        self.client.send(helo_command.encode())
        recv = self.client.recv(1024).decode()
        if tls_mode != "off":
            starttls = 'STARTTLS\r\n'
            self.client.send(starttls.encode())
            recv = self.client.recv(1024).decode()
            if recv[:3] != '220':
                print(recv)
                raise Exception('TLS加密失败')
            context = ssl.create_default_context()
            self.client = context.wrap_socket(self.client, server_hostname=self.server)
            self.client.send(helo_command.encode())
            recv = self.client.recv(1024).decode()

    def set_sender_receiver(self, sender, receiver):
        self.sender = sender
        if type(receiver) == type("1"):
            self.receivers.append(receiver)
        else:
            self.receivers = receiver

    def login(self, username, password):
        login = 'AUTH LOGIN\r\n'
        self.client.send(login.encode())
        recv = self.client.recv(1024).decode()
        encoded_username = base64.b64encode(username.encode()).decode() + '\r\n'
        self.client.send(encoded_username.encode())
        recv = self.client.recv(1024).decode()
        encoded_password = base64.b64encode(password.encode()).decode() + '\r\n'
        self.client.send(encoded_password.encode())
        recv = self.client.recv(1024).decode()
        if recv[:3] != "235":
            print(recv)
            raise Exception("登录失败")

    def mail(self, subject, content):
        mail_from = f'MAIL FROM: <{self.sender}>\r\n'
        self.client.send(mail_from.encode())
        recv = self.client.recv(1024).decode()
        if recv[:3] != "250":
            print(recv)
            raise Exception("MAIL FROM失败")
        for i in self.receivers:
            rcpt_to = f'RCPT TO: <{i}>\r\n'
            self.client.send(rcpt_to.encode('utf-8'))
            recv = self.client.recv(1024).decode()
            if recv[:3] != "250":
                print(recv)
                print("{i} 邮箱的MAIL TO失败")
        data = 'DATA\r\n'
        self.client.send(data.encode())
        recv = self.client.recv(1024).decode()
        if not recv.startswith('354'):
            print("DATA失败")
        self.gen_data(subject, content)
        self.client.send(self.data.encode())
        end_data = '\r\n.\r\n'
        self.client.send(end_data.encode())
        recv = self.client.recv(1024).decode()
        if not recv.startswith('250'):
            print(recv)
            raise Exception(f"内容发送失败")
        print("发送成功")

    def attach_file(self, data, name, context_type="attachment", id=None, disposition=None):
        self.attachment.append("")
        self.attachment[-1] += f"Content-Type: application/octet-stream; Name=\"{name}\"\n"
        self.attachment[-1] += "MIME-Version: 1.0\nContent-Transfer-Encoding: base64\n"
        if context_type != "attachment":
            self.attachment[-1] += f"Content-Type: {context_type}; name=\"{name}\"\n"  # image/png
        if id:
            self.attachment[-1] += f"Content-ID: <{id}>\n"
        if disposition:
            self.attachment[-1] += f"Content - Disposition: {disposition}; filename=\"{name}\"\n"
        else:
            self.attachment[-1] += f"Content - Disposition: {context_type}; filename=\"{name}\"\n\n"
        self.attachment[-1] += base64.b64encode(data).decode('utf-8')
        self.attachment[-1] += "\n\n"

    def gen_data(self, subject, conent):
        if not self.attachment and self.content_type == "text":
            self.data = f"From: <{self.sender}>\r\nSubject: {subject}\r\n\r\n{conent}"
            return
        self.data = "Content-Type: multipart/mixed; boundary=\"eertftwsxdrcfgvhhbjn\"\nMIME-Version: 1.0\n"
        self.data += f"From: {self.sender}\nSubject: {subject}\n\n--eertftwsxdrcfgvhhbjn\n"
        if self.content_type == "html":
            self.data += "Content-Type: text/html; charset=\"UTF-8\"\nContent-Transfer-Encoding: utf-8\n\n"
        else:
            self.data += "Content-Type: text/plain; charset=\"utf-8\"\nMIME-Version: 1.0\nContent-Transfer-Encoding: utf-8\n\n"
        self.data += conent
        self.data += "\n\n"
        for i in self.attachment:
            self.data += "--eertftwsxdrcfgvhhbjn\n"
            self.data += i
        self.data += "--eertftwsxdrcfgvhhbjn--"
        # print(self.data)

    def quit(self):
        quit_cmd = 'QUIT\r\n'
        self.client.send(quit_cmd.encode())


html_example = """
<html>
<head><title>Email with HTML Body</title></head>
<body>
<h1>This is an HTML Email</h1>
<p>Here is some <b>bold</b> text and an <a href="http://example.com">example link</a>.</p>
<img src="cid:123" alt="Embedded Image">
</body>
</html>
"""
service = My_Mail("smtp.qq.com", 587, content_type="html")
service.set_sender_receiver("2208689304@qq.com", "3102531970@qq.com")
# service.set_sender_receiver("2208689304@qq.com", ["3102531970@qq.com","123@qq.com"])       可以指定多个收件人
file_path = "C:\\Users\\31025\\Pictures\\Saved Pictures\\_5d21eac7-285c-4e41-b59f-ec19c1686292.jpg"
with open(file_path, 'rb') as f:
    service.attach_file(f.read(), "1.jpg", context_type="image/jpg", id=123, disposition="inline")
file_path = "C:\\Users\\31025\\Pictures\\Saved Pictures\\_8a0def6f-9aec-4c76-87bc-b51004366905.jpg"
with open(file_path, 'rb') as f:
    service.attach_file(f.read(), "2.jpg")
service.helo("EHLO", tls_mode="on")
service.login("2208689304@qq.com", "qqpkwikmzwoueaea")
service.mail(subject="111号111", content=html_example)
service.quit()
