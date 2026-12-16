import socket
import struct
import os
import random
from enum import Enum

CLIENT_VERSION = 1
BUFFER_SIZE = 1024
USER_ID_SIZE = 4  # 4 bytes

## 127.0.0.1:50160
# I cant send the server.info file so plz use port 50160 to connect to the server
# or copy the first comment line to your server.info file


class RequestCode(Enum):
    BACKUP_FILE = 100
    RESTORE_FILE = 200
    DELETE_FILE = 201
    LIST_CLIENT_FILES = 202


class ResponseCode(Enum):
    FILE_RESTORED = 210  # the file was found and successfully restored
    FILE_LIST_SENT = 211  # the list of all files was sent to the client
    FILE_OPERATION_SUCCESS = 212  # nackup or delete operation was successful
    FILE_NOT_FOUND = 1001  # The requested file does not exist
    CLIENT_HAS_NO_FILES = 1002  # no files exist on the server for this client
    SERVER_ERROR = 1003  # a general error occurred. Server issue


class ResponseFieldSize(Enum):
    VERSION = 1
    STATUS = 2
    NAME_LEN = 2
    PAYLOAD_BYTES = 4


class ResponseFieldPosition(Enum):
    VERSION_START = 0
    VERSION_END = ResponseFieldSize.VERSION.value
    STATUS_START = VERSION_END
    STATUS_END = STATUS_START + ResponseFieldSize.STATUS.value
    NAME_LEN_START = STATUS_END
    NAME_LEN_END = NAME_LEN_START + ResponseFieldSize.NAME_LEN.value


class Client:
    def __init__(self):
        try:
            file_handler = FileHandler()
            self.id = self.create_client_id(file_handler)
            self.ip, self.port = file_handler.get_server_address_from_file()
            self.backup_list = file_handler.get_backup_file_list()
            self.version = CLIENT_VERSION
        except Exception as e:
            print(f"Error: {e}")
            return

    # Generate a random 4-byte client ID
    def create_client_id(self, file_handler):
        bytes_id = random.randbytes(USER_ID_SIZE)
        id = int.from_bytes(bytes_id, byteorder="little")

        # Check if the ID already exists in the client_id.info file
        # not the best solution for check if the id is unique
        # better approach would be to check from the server if the id already exists but we cant change the protocol
        file_handler.add_to_client_id_file(id)
        return id

    # Create a connection to the server
    def create_connection(self):
        try:
            client_socket = socket.socket(
                socket.AF_INET, socket.SOCK_STREAM, socket.IPPROTO_TCP
            )
            client_socket.settimeout(10)
        except socket.error as e:
            raise (f"Error creating socket: {e}")

        try:
            client_socket.connect((self.ip, self.port))
        except socket.gaierror as e:
            raise (f"Address-related error connecting to server: {e}")
        except socket.error as e:
            raise (f"Connection error: {e}")

        return client_socket

    def close_connection(self, sock):
        sock.close()


# FileHandler class to handle file operations
class FileHandler:
    # Add the client ID to the client_id.info file
    def add_to_client_id_file(self, id):
        if os.path.exists("client_id.info"):
            with open("client_id.info", "r") as client_id_file:
                for line in client_id_file:
                    if str(id) == line.strip():
                        raise Exception("Client ID already exists")

            with open("client_id.info", "a") as client_id_file:
                # if not found, save the new ID to the file
                client_id_file.write(str(id) + "\n")
        else:
            # if file not found create it and save the new ID to the file
            with open("client_id.info", "w") as client_id_file:
                client_id_file.write(str(id) + "\n")

    # Get the server address from the server.info file
    def get_server_address_from_file(self):
        try:
            with open("server.info", "r") as server_info_file:
                ip, port = server_info_file.readline().strip().split(":")
        except FileNotFoundError:
            raise Exception("server.info file not found.")
        return ip, int(port)

    # Get the list of files from the backup.info file
    def get_backup_file_list(self):
        try:
            with open("backup.info", "r") as backup_info_file:
                file_names = [line.strip() for line in backup_info_file.readlines()]
        except FileNotFoundError:
            raise Exception("backup.info file not found.")
        return file_names

    # Create a file with the given content
    def create_file(self, filename, content):
        with open(filename, "wb") as file:
            file.write(content)

    def file_exists(self, filename):
        return os.path.exists(filename)


class RequestHandler:
    def __init__(self, client: Client):
        self.client = client

    # Request the list of files stored on the server (LIST_CLIENT_FILES = 202)
    def request_file_list(self):
        try:
            client_socket = self.client.create_connection()

            self.send_list_request(
                client_socket,
                self.client.id,
                self.client.version,
                RequestCode.LIST_CLIENT_FILES,
            )

            response = ResponseHandler().get_server_response(
                client_socket, RequestCode.LIST_CLIENT_FILES
            )

            status = self.get_error_status(response.status)
            if status:
                print(f"[FAILURE] - request_file_list - {status}")
            else:
                print(
                    f"[SUCCESS] - The file '{response.file_name}' containing the list of files stored on the server was received successfully."
                )
                print(f"The list of files:\n{response.payload.decode('ascii')}")

            self.client.close_connection(client_socket)
        except Exception as e:
            print(f"[FAILURE] - request_file_list - {e}")

    # Request to save a file to the server (BACKUP_FILE = 100)
    def request_file_save(self, filename):
        try:
            if not FileHandler().file_exists(filename):
                print(f"[FAILURE] - request_file_save - {filename} not found")
                return

            client_socket = self.client.create_connection()

            self.send_save_request(
                client_socket, self.client.id, self.client.version, filename
            )

            response = ResponseHandler().get_server_response(
                client_socket, RequestCode.BACKUP_FILE
            )

            status = self.get_error_status(response.status)

            if status:
                print(f"[FAILURE] - request_file_save - {status}")
            else:
                print(f"[SUCCESS] - {response.file_name} saved in the server")

            self.client.close_connection(client_socket)
        except Exception as e:
            print(f"[FAILURE] - request_file_save - {e}")

    # Request to retrieve a file from the server (RESTORE_FILE = 200)
    def request_file_retrieve(self, filename):
        try:
            client_socket = self.client.create_connection()

            self.send_request_with_file_name(
                client_socket,
                self.client.id,
                self.client.version,
                RequestCode.RESTORE_FILE,
                filename,
            )

            response = ResponseHandler().get_server_response(
                client_socket, RequestCode.RESTORE_FILE
            )

            status = self.get_error_status(response.status)
            if status:
                print(f"[FAILURE] - request_file_retrieve - {status}")
            else:
                restored_name = f"restored_{os.path.basename(filename)}"
                FileHandler().create_file(restored_name, response.payload)
                print(f"[SUCCESS] - {response.file_name} restored as {restored_name}")

            self.client.close_connection(client_socket)
        except Exception as e:
            print(f"[FAILURE] - request_file_retrieve - {e}")

    # Request to delete a file from the server (DELETE_FILE = 201)
    def request_file_delete(self, filename):
        try:
            client_socket = self.client.create_connection()

            self.send_request_with_file_name(
                client_socket,
                self.client.id,
                self.client.version,
                RequestCode.DELETE_FILE,
                filename,
            )

            response = ResponseHandler().get_server_response(
                client_socket, RequestCode.DELETE_FILE
            )

            status = self.get_error_status(response.status)
            if status:
                print(f"[FAILURE] - request_file_delete - {status}")
            else:
                print(f"[SUCCESS] - {response.file_name} deleted from the server")

            self.client.close_connection(client_socket)
        except Exception as e:
            print(f"[FAILURE] - request_file_delete - {e}")

    # Send a request to the server without a file name and payload used only for LIST_CLIENT_FILES
    def send_list_request(self, client_socket, user_id, version, op_code):
        try:
            package = struct.pack("<I B B", user_id, version, op_code.value)
            client_socket.sendall(package)
        except Exception as e:
            raise Exception(f"Error sending request: {e}")

    # Send a request to the server with a file name used for RESTORE_FILE, DELETE_FILE
    def send_request_with_file_name(
        self, client_socket, user_id, version, op_code, filename
    ):
        try:
            package = struct.pack(
                "<I B B H",
                user_id,
                version,
                op_code.value,
                len(filename),
            )
            package += filename.encode()

            if op_code == RequestCode.BACKUP_FILE:
                return package

            client_socket.sendall(package)
        except Exception as e:
            raise Exception(f"Error sending request: {e}")

    # Send a request to the server with a file name and payload used for BACKUP_FILE
    def send_save_request(self, client_socket, user_id, version, filename):
        try:
            package = self.send_request_with_file_name(
                client_socket, user_id, version, RequestCode.BACKUP_FILE, filename
            )
            with open(filename, "rb") as file:
                file_content = file.read()
            package += struct.pack("<I", len(file_content))
            package += file_content
            client_socket.sendall(package)
        except Exception as e:
            raise Exception(f"Error sending-save request: {e}")

    def get_error_status(self, response):
        if response == ResponseCode.FILE_NOT_FOUND.value:
            return "File not found!"
        elif response == ResponseCode.CLIENT_HAS_NO_FILES.value:
            return "You dont have any file in the server"
        elif response == ResponseCode.SERVER_ERROR.value:
            return "General error"
        else:
            return ""


# Struct with server response data (header and payload if exists)
class Response:
    def __init__(self, version, status, file_name="", payload=""):
        self.version = version
        self.status = status
        self.file_name = file_name
        self.payload = payload


class ResponseHandler:
    # Get the server response and return a Response object
    def get_server_response(self, client_socket, op_code):
        try:
            data = self.recieve_data(client_socket)
            version = self.get_version(data)
            response = self.get_response_code(data)
            error = self.is_error(response)

            payload = b""
            if error:
                return Response(version, response)

            file_name, file_name_end_position = self.get_file_name(data)
            if (
                op_code == RequestCode.LIST_CLIENT_FILES
                or op_code is RequestCode.RESTORE_FILE
            ):
                payload = self.get_payload(data, file_name_end_position)

            return Response(version, response, file_name, payload)
        except Exception as e:
            return Response(CLIENT_VERSION, ResponseCode.SERVER_ERROR.value)

    def get_version(self, data):
        version = struct.unpack(
            "<B",
            data[
                ResponseFieldPosition.VERSION_START.value : ResponseFieldPosition.VERSION_END.value
            ],
        )[0]
        return version

    # Get the file name from the recieve_data buffer (server respomse) and return it used in get_server_response func
    def get_response_code(self, data):
        response = struct.unpack(
            "<H",
            data[
                ResponseFieldPosition.STATUS_START.value : ResponseFieldPosition.STATUS_END.value
            ],
        )[0]
        return response

    # Get the file name from the recieve_data buffer (server respomse) and return it used in get_server_response func
    def get_file_name(self, data):
        name_len = struct.unpack(
            "<H",
            data[
                ResponseFieldPosition.NAME_LEN_START.value : ResponseFieldPosition.NAME_LEN_END.value
            ],
        )[0]
        filename = data[
            ResponseFieldPosition.NAME_LEN_END.value : ResponseFieldPosition.NAME_LEN_END.value
            + name_len
        ].decode("ascii")
        return filename, ResponseFieldPosition.NAME_LEN_END.value + name_len

    # Get the payload from the recieve_data buffer and return it
    def get_payload(self, data, payload_field_start_position):
        payload_size_end_position = (
            payload_field_start_position + ResponseFieldSize.PAYLOAD_BYTES.value
        )

        payload_size = struct.unpack(
            "<I",
            data[payload_field_start_position:payload_size_end_position],
        )[0]

        payload_start_position = payload_size_end_position
        payload_end_position = payload_start_position + payload_size
        payload = data[payload_start_position:payload_end_position]
        return payload

    # Receive data from the server and return the data buffer (the data includes the header and the payload if exists)
    def recieve_data(self, client_socket):
        try:
            data_buffer = b""

            while True:
                data = client_socket.recv(BUFFER_SIZE)
                if not data:
                    break
                data_buffer += data

            return data_buffer
        except socket.timeout:
            raise Exception("Socket timeout")
        except socket.error as e:
            raise Exception(f"Error receiving data: {e}")

    def is_error(self, response):
        if response == ResponseCode.FILE_NOT_FOUND.value:
            return True
        elif response == ResponseCode.CLIENT_HAS_NO_FILES.value:
            return True
        elif response == ResponseCode.SERVER_ERROR.value:
            return True
        else:
            return False


def main():

    try:
        client = Client()

        request = RequestHandler(client)
        request.request_file_list()
        request.request_file_save(client.backup_list[0])
        request.request_file_save(client.backup_list[1])
        request.request_file_list()
        request.request_file_retrieve(client.backup_list[0])
        request.request_file_delete(client.backup_list[0])
        request.request_file_retrieve(client.backup_list[0])

    except Exception as e:
        print(e)
        return

if __name__ == "__main__":
    main()
