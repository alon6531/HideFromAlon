from pydantic_settings import BaseSettings, SettingsConfigDict


class Settings(BaseSettings):
    homepage_host: str = "0.0.0.0"
    homepage_port: int = 9600
    game_port: int = 9000

    model_config = SettingsConfigDict(
        env_file=".env",
        env_file_encoding="utf-8",
        extra="ignore",
    )


settings = Settings()