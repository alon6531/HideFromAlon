from pydantic import BaseModel, Field


class RegisterRequest(BaseModel):
    username: str = Field(..., min_length=3, max_length=32, pattern=r"^[a-zA-Z0-9_]+$")
    password: str = Field(..., min_length=6, max_length=128)
    color: str = Field(default="#3498db", max_length=16)


class UserResponse(BaseModel):
    id: int
    username: str
    color: str

    model_config = {"from_attributes": True}

class LoginRequest(BaseModel):
    username: str = Field(..., min_length=3, max_length=32)
    password: str = Field(..., min_length=6, max_length=128)


class LoginResponse(BaseModel):
    id: int
    username: str
    color: str