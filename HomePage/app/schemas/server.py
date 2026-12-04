from pydantic import BaseModel, Field

class ServerInfo(BaseModel):
    host: str
    port: int
    status: str = "online"