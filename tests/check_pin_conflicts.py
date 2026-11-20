"""Check production GPIO modes against schematic roles; standard-library only."""
from pathlib import Path
import re
app = Path(__file__).resolve().parents[1] / 'firmware/app'
s = (app / 'Core/Src/main.c').read_text(encoding='utf-8')
gpio = s.split('static void MX_GPIO_Init(void)\n{')[1].split('/* USER CODE BEGIN MX_GPIO_Init_2 */')[0]
mode = None
pins = []
roles = {}
for line in gpio.splitlines():
    if 'GPIO_InitStruct.Mode =' in line:
        mode = re.search(r'GPIO_MODE_\w+', line).group()
    if 'GPIO_InitStruct.Pin =' in line:
        pins = re.findall(r'GPIO_PIN_(\d+)', line)
    match = re.search(r'HAL_GPIO_Init\(GPIO([A-E]),', line)
    if match:
        for pin in pins:
            key = match[1] + pin
            assert key not in roles, ('duplicate GPIO initialization', key)
            roles[key] = mode
for key in ['A0','A1','A4','A8','B0','B3','B4','B5','B6','B10','B11','B12','C9','D3','D4','D9','D11','D12','D14','D15']:
    assert roles[key] == 'GPIO_MODE_OUTPUT_PP', (key, roles.get(key))
for key in ['B7','B8','B9','E9','E12','E14','E15']:
    assert roles[key] == 'GPIO_MODE_INPUT', (key, roles.get(key))
for key in ['E11','E13']:
    assert roles[key] == 'GPIO_MODE_IT_RISING_FALLING'
assert not set(['C0','C1','C7','D5','D6','E2','E3','B1']) & roles.keys()
assert 'MX_USART3_UART_Init();' not in s
assert 'wind_speed_driver_init();' not in s
assert 'GPIO_PIN_0 | GPIO_PIN_3' in gpio
port = (app / '518p/bsp_518p_port.c').read_text()
assert '#define RS485_DE_PIN GPIO_PIN_8' in port and '#define RS485_DE_GPIO GPIOA' in port
print('PASS: GPIO roles, old-pin release, 485 direction and obsolete initialization checks')
