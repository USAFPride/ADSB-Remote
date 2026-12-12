"""Offline protocol and restart regressions for the DietPi feedback service."""
import importlib.util
from pathlib import Path
import socket
import threading
import unittest
from unittest.mock import patch
import subprocess

spec = importlib.util.spec_from_file_location("mlat_feedback", Path(__file__).resolve().parents[2] / "mlat_feedback.py")
fb = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fb)

class FeedbackTests(unittest.TestCase):
    def test_status_and_freshness(self):
        now=100000
        def sample(status,message="",stamp=99000,expiry=101000):
            return {"time":stamp,"expiry":expiry,"mlat":{"status":status,"message":message}}
        for status,message,expected in [
            ("green","Multilateration synchronized","synchronized"),
            ("green","Other","unknown"),("red","","disconnected"),
            ("yellow","","synchronizing"),("amber","","synchronizing"),
            ("orange","","synchronizing"),("blue","","unknown")]:
            self.assertEqual(fb.classify(sample(status,message),now),expected)
        for data in [None,{},sample("red",stamp=100001),
                     sample("red",expiry=100000),sample("red",stamp=69999),
                     {"time":True,"expiry":101000,"mlat":{}},
                     {"time":99000,"expiry":101000,"mlat":[]}]:
            self.assertEqual(fb.classify(data,now),"unknown")

    def test_backend_failures(self):
        for error in [OSError(),subprocess.TimeoutExpired("docker",1),subprocess.CalledProcessError(1,"docker")]:
            with patch.object(fb.subprocess,"run",side_effect=error):
                self.assertEqual(fb.read_status("test"),"unknown")
        for raw in [b"{",b"x"*16385]:
            with patch.object(fb.subprocess,"run",return_value=subprocess.CompletedProcess([],0,raw,b"")):
                self.assertEqual(fb.read_status("test"),"unknown")

    def exchange(self,server,payload):
        thread=threading.Thread(target=server.handle_request)
        server.timeout=2
        thread.start()
        try:
            with socket.create_connection(server.server_address,timeout=2) as client:
                client.sendall(payload)
                client.shutdown(socket.SHUT_WR)
                result=b""
                while True:
                    part=client.recv(128)
                    if not part: break
                    result+=part
                return result
        finally:
            thread.join(3)
            self.assertFalse(thread.is_alive())

    def test_auth_and_immediate_rebind(self):
        token=b"a"*64
        with fb.FeedbackServer(("127.0.0.1",0),fb.Handler) as server:
            address=server.server_address
            server.token=token
            server.container="test"
            with patch.object(fb,"read_status",return_value="synchronized") as read:
                for invalid in [b"b"*64+b"\n",b"a"*63+b"\n",token+b"x\n",token]:
                    self.assertEqual(self.exchange(server,invalid),b"")
                read.assert_not_called()
                self.assertEqual(self.exchange(server,token+b"\n"),b"synchronized\n")
                read.assert_called_once_with("test")
        with fb.FeedbackServer(address,fb.Handler) as server:
            server.token=token
            server.container="test"
            with patch.object(fb,"read_status",return_value="unknown"):
                self.assertEqual(self.exchange(server,token+b"\n"),b"unknown\n")

if __name__=="__main__":
    unittest.main()
