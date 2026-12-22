let columns = [
  '#', 'Part No.', 'Freq', 'SRAM', 'Flash', 'VMIN', 'VMAX', 'GPIO',
  'SPI', 'IIC', 'UART', 'RTC', 'IIS', 'CAN', 'USB2.0', 'Features', 'Package'
];

const head = document.querySelector('#table-head');
const body = document.querySelector('#table-body');
const search = document.querySelector('#search');
const packageFilter = document.querySelector('#package-filter');
const resultCount = document.querySelector('#result-count');
const table = document.querySelector('table');
const columnPicker = document.querySelector('#column-picker');
const columnMenu = document.querySelector('#column-menu');
const familyButtons = document.querySelectorAll('[data-dataset]');
const catalog = document.querySelector('.catalog');
const blockView = document.querySelector('#block-view');
const blockDiagram = document.querySelector('#block-diagram');
const diagramView = document.querySelector('#diagram-view');
const alternativeView = document.querySelector('#alternative-view');
const alternativeTable = document.querySelector('#alternative-table');
const alternativeTableHead = document.querySelector('#alternative-table-head');
const alternativeTableBody = document.querySelector('#alternative-table-body');
const alternativeNote = document.querySelector('#alternative-note');
const alternativeChipTabs = document.querySelector('#alternative-chip-tabs');
let activeAlternativeChip = 'CH32V002';
const alternativeChipButtonStyle = 'min-height:42px;flex:0 0 auto;padding:8px 14px;border:1px solid var(--line);border-radius:7px;background:var(--surface);color:var(--text);font:inherit;cursor:pointer';
const chipPartTabs = document.querySelector('#chip-part-tabs');
let activeChipPart = '';
const packageSelect = document.querySelector('#package-select');
const pinoutDiagram = document.querySelector('#pinout-diagram');

const datasets = {
  CH32V00x: '#embedded-ch32v00x-csv',
  CH32Vxx: '#embedded-ch32vxx-csv',
  'CH32X/L': '#embedded-ch32xl-csv',
  CH5xx: '#embedded-ch5xx-csv',
  Price: '#embedded-price-csv'
};

let chips = [];
const validDatasets = new Set(['CH32V00x', 'CH32Vxx', 'CH32X/L', 'CH5xx', 'Price', 'Block', 'Diagram', 'Alternative']);
const initialDataset = new URLSearchParams(window.location.search).get('family');
let activeDataset = validDatasets.has(initialDataset) ? initialDataset : 'CH32V00x';
let sortColumn = activeDataset === 'Price' ? 2 : null;
let sortDirection = 1;
const visibleColumns = new Set(columns.map((_, index) => index));
const columnWidths = [38, 82, 100, 52, 80, 62, 62, 56, 42, 42, 42, 42, 54, 54, 96, 72, 100];
const alternativeFunctionColumnsByChip = {
  CH32V208: ['ADC', 'TIM1', 'TIM2', 'UART', 'USB', 'I2C', 'SPI', 'ETH', 'OPA', 'CAN', 'SYS'],
  CH32V002: ['ADC', 'TIM1', 'TIM2', 'UART', 'I2C', 'SPI', 'SYS'],
  CH32V004: ['ADC', 'TIM1', 'TIM2', 'UART', 'I2C', 'SPI', 'SYS'],
  CH32V006: ['ADC', 'TIM1', 'TIM2', 'UART', 'I2C', 'SPI', 'OPA', 'SYS'],
  CH32V003: ['ADC', 'TIM1', 'TIM2', 'UART', 'I2C', 'SPI', 'OPA', 'SYS'],
  CH32V203: ['ADC', 'TIM1', 'TIM2', 'UART', 'USB', 'I2C', 'SPI', 'ETH', 'OPA', 'CAN', 'SYS'],
  'CH32V3xx': ['ADC/DAC', 'TIM1', 'TIM2', 'UART', 'USB', 'I2C', 'SPI/I2S', 'ETH', 'FSMC/SDIO', 'DVP', 'OPA', 'CAN', 'SYS'],
  'CH32V4xx': ['ADC/DAC', 'TIM1/8', 'TIM2/3/4/5', 'USART1/2/3/4/5', 'USART6/7/8/9/10', 'I2C/I3C', 'SPI/I2S', 'USB', 'ETH', 'FSMC/SDIO', 'LTDC', 'DVP', 'OPA', 'CAN', 'SYS']
};
alternativeFunctionColumnsByChip.CH32V007 = [...alternativeFunctionColumnsByChip.CH32V006.slice(0, -1), 'CMP', 'SYS'];
const alternativePinFunctionsByChip = {
  CH32V208: [
  { pin: 'PA0', func: { ADC: 'A_IN0', TIM: 'T2_CH1, T2_ETR, T2_CH1_ETR_2, T5_CH1', UART: 'UART2_CTS', SYS: 'WKUP' } },
  { pin: 'PA1', func: { ADC: 'A_IN1', TIM: 'T2_CH2, T2_CH2_2, T5_CH2', UART: 'UART2_RTS' } },
  { pin: 'PA2', func: { ADC: 'A_IN2', TIM: 'T2_CH3, T2_CH3_1, T5_CH3', UART: 'UART2_TX', OPA: 'OPA2_OUT0' } },
  { pin: 'PA3', func: { ADC: 'A_IN3', TIM: 'T2_CH4, T2_CH4_1, T5_CH4', UART: 'UART2_RX', OPA: 'OPA1_OUT0' } },
  { pin: 'PA4', func: { ADC: 'A_IN4', UART: 'UART2_CK', SPI: 'SPI1_NSS', OPA: 'OPA2_OUT1' } },
  { pin: 'PA5', func: { ADC: 'A_IN5', UART: 'UART1_CTS_2, UART1_CK_3', SPI: 'SPI1_SCK', OPA: 'OPA2_CH1N' } },
  { pin: 'PA6', func: { ADC: 'A_IN6', T1: 'T1_BKIN_1', TIM: 'T3_CH1', UART: 'UART1_TX_3', SPI: 'SPI1_MISO', OPA: 'OPA1_CH1N' } },
  { pin: 'PA7', func: { ADC: 'A_IN7', T1: 'T1_CH1N_1', TIM: 'T3_CH2', UART: 'UART1_RX_3', SPI: 'SPI1_MOSI', OPA: 'OPA2_CH1P' } },
  { pin: 'PA8', func: { T1: 'T1_CH1, T1_CH1_1', UART: 'UART1_CK, UART1_CK_1, UART1_RX_2', SYS: 'MCO' } },
  { pin: 'PA9', func: { T1: 'T1_CH2, T1_CH2_1', UART: 'UART1_TX, UART1_RTS_2' } },
  { pin: 'PA10', func: { T1: 'T1_CH3, T1_CH3_1', UART: 'UART1_RX, UART1_CK_2' } },
  { pin: 'PA11', func: { T1: 'T1_CH4, T1_CH4_1', UART: 'UART1_CTS, UART1_CTS_1', USB: 'USBDM', CAN: 'CAN1_RX' } },
  { pin: 'PA12', func: { T1: 'T1_ETR, T1_ETR_1', UART: 'UART1_RTS, UART1_RTS_1', USB: 'USBDP', CAN: 'CAN1_TX' } },
  { pin: 'PA13', func: { SYS: 'SWDIO' } },
  { pin: 'PA14', func: { SYS: 'SWCLK' } },
  { pin: 'PA15', func: { TIM: 'T2_CH1_ETR_1, T2_CH1_ETR_3', SPI: 'SPI1_NSS' } },
  { pin: 'PB0', func: { ADC: 'A_IN8', T1: 'T1_CH2N_1', TIM: 'T3_CH3, T3_CH3_2', UART: 'UART4_TX_1', OPA: 'OPA1_CH1P' } },
  { pin: 'PB1', func: { ADC: 'A_IN9', T1: 'T1_CH3N_1', TIM: 'T3_CH4, T3_CH4_2', UART: 'UART4_RX_1', OPA: 'OPA1_OUT1' } },
  { pin: 'PB2', func: { SYS: 'BOOT1' } },
  { pin: 'PB3', func: { TIM: 'T2_CH2_1, T2_CH2_3', SPI: 'SPI1_SCK' } },
  { pin: 'PB4', func: { TIM: 'T3_CH1_2', SPI: 'SPI1_MISO' } },
  { pin: 'PB5', func: { TIM: 'T3_CH2_2', I2C: 'I2C1_SMBA', SPI: 'SPI1_MOSI' } },
  { pin: 'PB6', func: { TIM: 'T4_CH1', UART: 'UART1_TX_1', USB: 'USBFS_DM', I2C: 'I2C1_SCL' } },
  { pin: 'PB7', func: { TIM: 'T4_CH2', UART: 'UART1_RX_1', USB: 'USBFS_DP', I2C: 'I2C1_SDA' } },
  { pin: 'PB8', func: { TIM: 'T4_CH3', I2C: 'I2C1_SCL', CAN: 'CAN1_RX' } },
  { pin: 'PB9', func: { TIM: 'T4_CH4', I2C: 'I2C1_SDA', CAN: 'CAN1_TX' } },
  { pin: 'PB10', func: { TIM: 'T2_CH3_2, T2_CH3_3', UART: 'UART3_TX', I2C: 'I2C2_SCL', OPA: 'OPA2_CH0N' } },
  { pin: 'PB11', func: { TIM: 'T2_CH4_2, T2_CH4_3', UART: 'UART3_RX', I2C: 'I2C2_SDA', OPA: 'OPA1_CH0N' } },
  { pin: 'PB12', func: { T1: 'T1_BKIN', UART: 'UART3_CK', I2C: 'I2C2_SMBA', SPI: 'SPI2_NSS' } },
  { pin: 'PB13', func: { T1: 'T1_CH1N', UART: 'UART3_CTS, UART3_CTS_1', SPI: 'SPI2_SCK' } },
  { pin: 'PB14', func: { T1: 'T1_CH2N', UART: 'UART3_RTS, UART3_RTS_1', SPI: 'SPI2_MISO', OPA: 'OPA2_CH0P' } },
  { pin: 'PB15', func: { T1: 'T1_CH3N', UART: 'UART1_TX_2', SPI: 'SPI2_MOSI', OPA: 'OPA1_CH0P' } },
  { pin: 'PC0', func: { ADC: 'A_IN10' } },
  { pin: 'PC1', func: { ADC: 'A_IN11' } },
  { pin: 'PC2', func: { ADC: 'A_IN12' } },
  { pin: 'PC3', func: { ADC: 'A_IN13' } },
  { pin: 'PC4', func: { ADC: 'A_IN14', UART: 'UART1_CTS_3' } },
  { pin: 'PC5', func: { ADC: 'A_IN15', UART: 'UART1_RTS_3' } },
  { pin: 'PC6', func: { TIM: 'T3_CH1_3', ETH: 'RXP' } },
  { pin: 'PC7', func: { TIM: 'T3_CH2_3', ETH: 'RXN' } },
  { pin: 'PC8', func: { TIM: 'T3_CH3_3', ETH: 'TXP' } },
  { pin: 'PC9', func: { TIM: 'T3_CH4_3', ETH: 'TXN' } },
  { pin: 'PC10', func: { UART: 'UART4_TX, UART3_TX_1' } },
  { pin: 'PC11', func: { UART: 'UART4_RX, UART3_RX_1' } },
  { pin: 'PC12', func: { UART: 'UART3_CK_1' } },
  { pin: 'PC13', func: { SYS: 'TAMPER_RTC' } },
  { pin: 'PC14', func: { SYS: 'OSC32_IN' } },
  { pin: 'PC15', func: { SYS: 'OSC33_OUT' } },
  { pin: 'PD2', func: { TIM: 'T3_ETR, T3_ETR_2, T3_ETR_3' } }
  ],
  CH32V002: [
    { pin: 'PA1', func: { ADC: 'A_IN1', T1: 'CH2, CH2_1, CH2_9', TIM: 'CH2_5, CH2_6', UART: 'URX_8', SYS: 'XI', SPI: 'SCK_5' } },
    { pin: 'PA2', func: { ADC: 'A_IN0, A_IETR_1', T1: 'CH3_9, CH2N, CH2N_1, CH2N_4, CH2N_5, CH2N_6', TIM: 'CH3_5, CH3_6, CH3_7', SYS: 'XO', SPI: 'MOSI_5' } },
    { pin: 'PC0', func: { T1: 'CH3_2, CH1N_7, CH1N_9', TIM: 'CH1_ETR_4, CH3, CH3_1', UART: 'UTX_3', SPI: 'NSS_1, MOSI_3' } },
    { pin: 'PC1', func: { T1: 'CH2N_7, CH2N_9, BKIN_2, BKIN_3', TIM: 'CH1_ETR_1, CH1_ETR_3, CH2_4, CH4_2', UART: 'URX_3', I2C: 'SDA', SPI: 'NSS, NSS_5' } },
    { pin: 'PC2', func: { ADC: 'A_RETR_1', T1: 'CH3N_7, CH3N_9, BKIN, BKIN_1, ETR_3', TIM: 'CH2_2', UART: 'URTS, URTS_2', I2C: 'SCL' } },
    { pin: 'PC3', func: { T1: 'CH3, CH3_1, CH3_5, CH1N_2, CH1N_3', TIM: 'CH3_4', UART: 'UCTS_2' } },
    { pin: 'PC4', func: { ADC: 'A_IN2', T1: 'CH1_3, CH1_7, CH1_8, CH4, CH4_1, CH2N_2', UART: 'URX_9', SYS: 'MCO', SPI: 'NSS_2, NSS_6' } },
    { pin: 'PC5', func: { T1: 'CH2_7, CH2_8, CH3_3, ETR, ETR_2', TIM: 'CH1_ETR_2', UART: 'UTX_6', I2C: 'SCL_2', SPI: 'SCK_1, SCK' } },
    { pin: 'PC6', func: { T1: 'CH1_2, CH3_7, CH3_8, CH3N_3', UART: 'URX_6, UCTS_1, UCTS_3', I2C: 'SDA_2', SPI: 'MOSI, MOSI_1' } },
    { pin: 'PC7', func: { T1: 'CH2_2, CH2_3, CH4_7, CH4_8', TIM: 'CH2_3', UART: 'UCTS_6, UCTS_7, URTS_1, URTS_3', SPI: 'MISO, MISO_1, MISO_6' } },
    { pin: 'PD0', func: { T1: 'CH1N, CH1N_1, CH3N_4, CH3N_5, CH3N_6', UART: 'UTX_2', I2C: 'SDA_1' } },
    { pin: 'PD1', func: { ADC: 'A_IETR', T1: 'CH4_4, CH4_5, CH3N, CH3N_1, CH3N_2', UART: 'UTX_4, URX_2, URX_5', SYS: 'SWIO, SWDIO', I2C: 'SCL_1, SDA_4' } },
    { pin: 'PD2', func: { ADC: 'A_IN3', T1: 'CH1, CH1_1, CH2N_3', TIM: 'CH3_2', UART: 'UCTS_8', SPI: 'SCK_2' } },
    { pin: 'PD3', func: { ADC: 'A_IN4, A_RETR', T1: 'CH4_2', TIM: 'CH1_ETR_7, CH2, CH2_1', UART: 'UCTS, URTS_8', SPI: 'NSS_4, MOSI_2' } },
    { pin: 'PD4', func: { ADC: 'A_IN7', T1: 'CH4_3, ETR_1, ETR_4, ETR_5, ETR_6', TIM: 'CH1_ETR, CH2_7', UART: 'URTS_9', SPI: 'SCK_4' } },
    { pin: 'PD5', func: { ADC: 'A_IN5', TIM: 'CH4_3', UART: 'UTX, URX_1, UCTS_9', SPI: 'MISO_4' } },
    { pin: 'PD6', func: { ADC: 'A_IN6', TIM: 'CH3_3', UART: 'UTX_1, URX', SPI: 'MOSI_4' } },
    { pin: 'PD7', func: { TIM: 'CH4, CH4_1', UART: 'UCTS_4, UCTS_5', SYS: 'RST' } }
  ],
  CH32V003: [
    { pin: 'PA1', func: { ADC: 'A1', T1: 'CH2, CH2_2', SYS: 'OSCI', OPA: 'OPN0' } },
    { pin: 'PA2', func: { ADC: 'A0, AETR2_1', T1: 'CH2N, CH2N_2', SYS: 'OSCO', OPA: 'OPP0' } },
    { pin: 'PC0', func: { T1: 'CH3_1', TIM: 'CH3, CH3_2', UART: 'UTX_3', SPI: 'NSS_1' } },
    { pin: 'PC1', func: { T1: 'BKIN_1, BKIN_3', TIM: 'CH4_1, CH1ETR(1)_2, CH1ETR(1)_3', UART: 'URX_3', I2C: 'SDA', SPI: 'NSS' } },
    { pin: 'PC2', func: { ADC: 'AETR_1', T1: 'BKIN, ETR_3, BKIN_2', TIM: 'CH2_1', UART: 'URTS, URTS_1', I2C: 'SCL' } },
    { pin: 'PC3', func: { T1: 'CH3, CH1N_1, CH3_2, CH1N_3', UART: 'UCTS_1' } },
    { pin: 'PC4', func: { ADC: 'A2', T1: 'CH4, CH2N_1, CH4_2, CH1_3', SYS: 'MCO' } },
    { pin: 'PC5', func: { T1: 'ETR, CH3_3, ETR_1', TIM: 'CH1ETR(1)_1', UART: 'UCK_3', I2C: 'SCL_2, SCL_3', SPI: 'SCK, SCK_1' } },
    { pin: 'PC6', func: { T1: 'CH1_1, CH3N_3', UART: 'UCTS_2, UCTS_3', I2C: 'SDA_2, SDA_3', SPI: 'MOSI, MOSI_1' } },
    { pin: 'PC7', func: { T1: 'CH2_1, CH2_3', TIM: 'CH2_3', UART: 'URTS_2, URTS_3', SPI: 'MISO, MISO_1' } },
    { pin: 'PD0', func: { T1: 'CH1N, CH1N_2', UART: 'UTX_1', I2C: 'SDA_1', OPA: 'OPN1' } },
    { pin: 'PD1', func: { ADC: 'AETR2', T1: 'CH3N, CH3N_1, CH3N_2', UART: 'URX_1', I2C: 'SCL_1', SYS: 'SWIO' } },
    { pin: 'PD2', func: { ADC: 'A3', T1: 'CH1, CH2N_3, CH1_2', TIM: 'CH3_1' } },
    { pin: 'PD3', func: { ADC: 'A4, AETR', T1: 'CH4_1', TIM: 'CH2, CH2_2', UART: 'UCTS' } },
    { pin: 'PD4', func: { ADC: 'A7', T1: 'ETR_2, CH4_3', TIM: 'CH1ETR(1)', UART: 'UCK' } },
    { pin: 'PD5', func: { ADC: 'A5', TIM: 'CH4_3', UART: 'UTX, URX_2' } },
    { pin: 'PD6', func: { ADC: 'A6', TIM: 'CH3_3', UART: 'URX, UTX_2' } },
    { pin: 'PD7', func: { TIM: 'CH4, CH4_2', UART: 'UCK_1, UCK_2', SYS: 'NRST', OPA: 'OPP1' } }
  ]
};
  alternativePinFunctionsByChip.CH32V004 = [
    { pin: 'PA1', func: { ADC: 'A_IN1', T1: 'CH2, CH2_1, CH2_9', TIM: 'CH2_5, CH2_6', UART: 'URX_8', SYS: 'XI', SPI: 'SCK_5' } },
    { pin: 'PA2', func: { ADC: 'A_IN0, A_IETR_1', T1: 'CH3_9, CH2N, CH2N_1, CH2N_4, CH2N_5, CH2N_6', TIM: 'CH3_5, CH3_6, CH3_7', SYS: 'XO', SPI: 'MOSI_5' } },
    { pin: 'PC0', func: { T1: 'CH3_2, CH1N_7, CH1N_9', TIM: 'CH1_ETR_4, CH3, CH3_1', UART: 'UTX_3', SPI: 'NSS_1, MOSI_3' } },
    { pin: 'PC1', func: { T1: 'CH2N_7, CH2N_9, BKIN_2, BKIN_3', TIM: 'CH1_ETR_1, CH1_ETR_3, CH2_4, CH4_2', UART: 'URX_3', I2C: 'SDA', SPI: 'NSS, NSS_5' } },
    { pin: 'PC2', func: { ADC: 'A_RETR_1', T1: 'CH3N_7, CH3N_9, BKIN, BKIN_1, ETR_3', TIM: 'CH2_2', UART: 'URTS, URTS_2', I2C: 'SCL' } },
    { pin: 'PC3', func: { T1: 'CH3, CH3_1, CH3_5, CH1N_2, CH1N_3', TIM: 'CH3_4', UART: 'UCTS_2' } },
    { pin: 'PC4', func: { ADC: 'A_IN2', T1: 'CH1_3, CH1_7, CH1_8, CH4, CH4_1, CH2N_2', UART: 'URX_9', SYS: 'MCO', SPI: 'NSS_2, NSS_6' } },
    { pin: 'PC5', func: { T1: 'CH2_7, CH2_8, CH3_3, ETR, ETR_2', TIM: 'CH1_ETR_2', UART: 'UTX_6', I2C: 'SCL_2', SPI: 'SCK_1, SCK' } },
    { pin: 'PC6', func: { T1: 'CH1_2, CH3_7, CH3_8, CH3N_3', UART: 'URX_6, UCTS_1, UCTS_3', I2C: 'SDA_2', SPI: 'MOSI, MOSI_1' } },
    { pin: 'PC7', func: { T1: 'CH2_2, CH2_3, CH4_7, CH4_8', TIM: 'CH2_3', UART: 'UCTS_6, UCTS_7, URTS_1, URTS_3', SPI: 'MISO, MISO_1, MISO_6' } },
    { pin: 'PD0', func: { T1: 'CH1N, CH1N_1, CH3N_4, CH3N_5, CH3N_6', UART: 'UTX_2', I2C: 'SDA_1' } },
    { pin: 'PD1', func: { ADC: 'A_IETR', T1: 'CH4_4, CH4_5, CH3N, CH3N_1, CH3N_2', UART: 'UTX_4, URX_2, URX_5', SYS: 'SWIO, SWDIO', I2C: 'SCL_1, SDA_4' } },
    { pin: 'PD2', func: { ADC: 'A_IN3', T1: 'CH1, CH1_1, CH2N_3', TIM: 'CH3_2', UART: 'UCTS_8', SPI: 'SCK_2' } },
    { pin: 'PD3', func: { ADC: 'A_IN4, A_RETR', T1: 'CH4_2', TIM: 'CH1_ETR_7, CH2, CH2_1', UART: 'UCTS, URTS_8', SPI: 'NSS_4, MOSI_2' } },
    { pin: 'PD4', func: { ADC: 'A_IN7', T1: 'CH4_3, ETR_1, ETR_4, ETR_5, ETR_6', TIM: 'CH1_ETR, CH2_7', UART: 'URTS_9', SPI: 'SCK_4' } },
    { pin: 'PD5', func: { ADC: 'A_IN5', TIM: 'CH4_3', UART: 'UTX, URX_1, UCTS_9', SPI: 'MISO_4' } },
    { pin: 'PD6', func: { ADC: 'A_IN6', TIM: 'CH3_3', UART: 'UTX_1, URX', SPI: 'MOSI_4' } },
    { pin: 'PD7', func: { TIM: 'CH4, CH4_1', UART: 'UCTS_4, UCTS_5', SYS: 'RST' } }
  ];
alternativePinFunctionsByChip.CH32V006 = [
  { pin: 'PA0', func: { T1: 'CH1_9, CH1N_4, CH1N_5, CH1N_6', TIM: 'CH1_ETR_5', UART: 'UTX1_8, UTX1_9, UCTS2_2, UCTS2_3' } },
  { pin: 'PA1', func: { ADC: 'A_IN1', T1: 'CH2, CH2_1, CH2_9', TIM: 'CH2_5, CH2_6', UART: 'URX1_8, URTS2_2, URTS2_3, URTS2_4, URTS2_5', SYS: 'XI', SPI: 'SCK_5', OPA: 'OPA_N0' } },
  { pin: 'PA2', func: { ADC: 'A_IN0, A_IETR_1', T1: 'CH3_9, CH2N, CH2N_1, CH2N_4, CH2N_5, CH2N_6', TIM: 'CH3_5, CH3_6, CH3_7', UART: 'UTX2_2', SYS: 'XO', SPI: 'MOSI_5', OPA: 'OPA_P0' } },
  { pin: 'PA3', func: { T1: 'CH1_4, CH1_5, CH1_6, CH4_9, CH1N_8', TIM: 'CH4_5, CH4_6, CH4_7', UART: 'URX2_2' } },
  { pin: 'PA4', func: { UART: 'UTX2_1, UCTS2, UCTS2_5', OPA: 'OPA_N2' } },
  { pin: 'PA5', func: { UART: 'URTS1_4, URTS1_5, URX2_1, URX2_6, URTS2', OPA: 'OPA_OUT1' } },
  { pin: 'PA6', func: { UART: 'UTX2_6' } },
  { pin: 'PA7', func: { T1: 'BKIN_6', UART: 'UTX2, UCTS2_1, UCTS2_6', SYS: 'RST' } },
  { pin: 'PB0', func: { T1: 'CH2_4, CH2_5, CH2_6, CH2N_8', UART: 'UTX2_4', SPI: 'NSS_3' } },
  { pin: 'PB1', func: { T1: 'CH3_4, CH3_6, CH3N_8', TIM: 'CH1_ETR_6', UART: 'URX2_4', SPI: 'SCK_3' } },
  { pin: 'PB2', func: { T1: 'CH4_6, BKIN_7, BKIN_8, BKIN_9', SPI: 'MISO_3' } },
  { pin: 'PB3', func: { T1: 'BKIN_4, BKIN_5', TIM: 'CH2_2', UART: 'UTX1_5, URX1_4, URX2, URTS2_1, URTS2_6', SYS: 'SWCLK', I2C: 'I2C_SCL_4', SPI: 'MISO_2' } },
  { pin: 'PB4', func: { T1: 'ETR_7, ETR_8, ETR_9', UART: 'URTS1_6, URTS1_7', SPI: 'MOSI_6' } },
  { pin: 'PB5', func: { UART: 'UTX1_7', I2C: 'I2C_SCL_3', SPI: 'SCK_6, MISO_5' } },
  { pin: 'PB6', func: { TIM: 'CH4_4', UART: 'URX1_7, UCTS2_4', I2C: 'I2C_SDA_3' } },
  { pin: 'PC0', func: { T1: 'CH3_2, CH1N_7, CH1N_9', TIM: 'CH1_ETR_4, CH3, CH3_1', UART: 'UTX1_3', SPI: 'NSS_1, MOSI_3' } },
  { pin: 'PC1', func: { T1: 'CH2N_7, CH2N_9, BKIN_2, BKIN_3', TIM: 'CH1_ETR_1, CH1_ETR_3, CH2_4, CH4_2', UART: 'URX1_3', I2C: 'I2C_SDA', SPI: 'NSS, NSS_5' } },
  { pin: 'PC2', func: { ADC: 'A_RETR_1', T1: 'CH3N_7, CH3N_9, BKIN, BKIN_1, ETR_3', TIM: 'CH2_2', UART: 'URTS1, URTS1_2', I2C: 'I2C_SCL' } },
  { pin: 'PC3', func: { T1: 'CH3, CH3_1, CH3_5, CH1N_2, CH1N_3', TIM: 'CH3_4', UART: 'UCTS1_2' } },
  { pin: 'PC4', func: { ADC: 'A_IN2', T1: 'CH1_3, CH1_7, CH1_8, CH4, CH4_1, CH2N_2', UART: 'URX1_9, UTX2_5', SYS: 'MCO', SPI: 'NSS_2, NSS_6' } },
  { pin: 'PC5', func: { T1: 'CH2_7, CH2_8, CH3_3, ETR, ETR_2', TIM: 'CH1_ETR_2', UART: 'UTX1_6', SYS: 'RST(1)', I2C: 'I2C_SCL_2', SPI: 'SCK, SCK_1' } },
  { pin: 'PC6', func: { T1: 'CH1_2, CH3_7, CH3_8, CH3N_3', UART: 'URX1_6, UCTS1_1, UCTS1_3', I2C: 'I2C_SDA_2', SPI: 'MOSI, MOSI_1' } },
  { pin: 'PC7', func: { T1: 'CH2_2, CH2_3, CH4_7, CH4_8', TIM: 'CH2_3', UART: 'UCTS1_6, UCTS1_7, URTS1_1, URTS1_3', SPI: 'MISO, MISO_1, MISO_6' } },
  { pin: 'PD0', func: { T1: 'CH1N, CH1N_1, CH3N_4, CH3N_5, CH3N_6', UART: 'UTX1_2', I2C: 'I2C_SDA_1', OPA: 'OPA_N1' } },
  { pin: 'PD1', func: { ADC: 'A_IETR', T1: 'CH4_4, CH4_5, CH3N, CH3N_1, CH3N_2', UART: 'UTX1_4, URX1_2, URX1_5, URX2_5', SYS: 'SWIO, SWDIO', I2C: 'I2C_SCL_1, I2C_SDA_4', OPA: 'OPA_P3' } },
  { pin: 'PD2', func: { ADC: 'A_IN3', T1: 'CH1, CH1_1, CH2N_3', TIM: 'CH3_2', UART: 'UCTS1_8, UTX2_3', SPI: 'SCK_2' } },
  { pin: 'PD3', func: { ADC: 'A_IN4, A_RETR', T1: 'CH4_2', TIM: 'CH1_ETR_7, CH2, CH2_1', UART: 'UCTS1, URTS1_8, URX2_3', SPI: 'NSS_4, MOSI_2', OPA: 'OPA_P2' } },
  { pin: 'PD4', func: { ADC: 'A_IN7', T1: 'CH4_3, ETR_1, ETR_4, ETR_5, ETR_6', TIM: 'CH1_ETR, CH2_7', UART: 'URTS1_9', SPI: 'SCK_4', OPA: 'OPA_OUT0' } },
  { pin: 'PD5', func: { ADC: 'A_IN5', TIM: 'CH4_3', UART: 'UTX1, URX1_1, UCTS1_9', SPI: 'MISO_4' } },
  { pin: 'PD6', func: { ADC: 'A_IN6', TIM: 'CH3_3', UART: 'UTX1_1, URX1', SPI: 'MOSI_4' } },
  { pin: 'PD7', func: { TIM: 'CH4, CH4_1', UART: 'UCTS1_4, UCTS1_5', SYS: 'RST', OPA: 'OPA_P1' } }
];
alternativePinFunctionsByChip.CH32V007 = [
  { pin: 'PA0', func: { T1: 'CH1_9, CH1N_4, CH1N_5, CH1N_6', TIM: 'CH1_ETR_5', UART: 'UTX1_8, UTX1_9, UCTS2_2, UCTS2_3' } },
  { pin: 'PA1', func: { ADC: 'A_IN1', T1: 'CH2, CH2_1, CH2_9', TIM: 'CH2_5, CH2_6', UART: 'URX1_8, URTS2_2, URTS2_3, URTS2_4, URTS2_5', SYS: 'XI', SPI: 'SCK_5', OPA: 'OPA_N0' } },
  { pin: 'PA2', func: { ADC: 'A_IN0, A_IETR_1', T1: 'CH3_9, CH2N, CH2N_1, CH2N_4, CH2N_5, CH2N_6', TIM: 'CH3_5, CH3_6, CH3_7', UART: 'UTX2_2', SYS: 'XO', SPI: 'MOSI_5', OPA: 'OPA_P0' } },
  { pin: 'PA3', func: { T1: 'CH1_4, CH1_5, CH1_6, CH4_9, CH1N_8', TIM: 'CH4_5, CH4_6, CH4_7', UART: 'URX2_2' } },
  { pin: 'PA4', func: { UART: 'UTX2_1, UCTS2, UCTS2_5', OPA: 'OPA_N2' } },
  { pin: 'PA5', func: { UART: 'URTS1_4, URTS1_5, URX2_1, URX2_6, URTS2', OPA: 'OPA_OUT1' } },
  { pin: 'PA6', func: { UART: 'UTX2_6', CMP: 'CMP1_N2' } },
  { pin: 'PA7', func: { T1: 'BKIN_6', UART: 'UTX2, UCTS2_1, UCTS2_6' } },
  { pin: 'PB0', func: { T1: 'CH2_4, CH2_5, CH2_6, CH2N_8', UART: 'UTX2_4', SPI: 'NSS_3' } },
  { pin: 'PB1', func: { T1: 'CH3_4, CH3_6, CH3N_8', TIM: 'CH1_ETR_6', UART: 'URX2_4', SPI: 'SCK_3' } },
  { pin: 'PB2', func: { T1: 'CH4_6, BKIN_7, BKIN_8, BKIN_9', SPI: 'MISO_3' } },
  { pin: 'PB3', func: { T1: 'BKIN_4, BKIN_5', TIM: 'CH2_2', UART: 'UTX1_5, URX1_4, URX2, URTS2_1, URTS2_6', SYS: 'SWCLK', I2C: 'I2C_SCL_4', SPI: 'MISO_2', CMP: 'CMP1_P1' } },
  { pin: 'PB4', func: { T1: 'ETR_7, ETR_8, ETR_9', UART: 'URTS1_6, URTS1_7', SPI: 'MOSI_6' } },
  { pin: 'PB5', func: { UART: 'UTX1_7', I2C: 'I2C_SCL_3', SPI: 'SCK_6, MISO_5' } },
  { pin: 'PB6', func: { TIM: 'CH4_4', UART: 'URX1_7, UCTS2_4', I2C: 'I2C_SDA_3' } },
  { pin: 'PC0', func: { T1: 'CH3_2, CH1N_7, CH1N_9', TIM: 'CH1_ETR_4, CH3, CH3_1', UART: 'UTX1_3', SPI: 'NSS_1, MOSI_3', CMP: 'CMP1_OUT0' } },
  { pin: 'PC1', func: { T1: 'CH2N_7, CH2N_9, BKIN_2, BKIN_3', TIM: 'CH1_ETR_1, CH1_ETR_3, CH2_4, CH4_2', UART: 'URX1_3', I2C: 'I2C_SDA', SPI: 'NSS, NSS_5' } },
  { pin: 'PC2', func: { ADC: 'A_RETR_1', T1: 'CH3N_7, CH3N_9, BKIN, BKIN_1, ETR_3', TIM: 'CH2_2', UART: 'URTS1, URTS1_2', I2C: 'I2C_SCL', CMP: 'CMP1_N0' } },
  { pin: 'PC3', func: { T1: 'CH3, CH3_1, CH3_5, CH1N_2, CH1N_3', TIM: 'CH3_4', UART: 'UCTS1_2' } },
  { pin: 'PC4', func: { ADC: 'A_IN2', T1: 'CH1_3, CH1_7, CH1_8, CH4, CH4_1, CH2N_2', UART: 'URX1_9, UTX2_5', SYS: 'MCO', SPI: 'NSS_2, NSS_6' } },
  { pin: 'PC5', func: { T1: 'CH2_7, CH2_8, CH3_3, ETR, ETR_2', TIM: 'CH1_ETR_2', UART: 'UTX1_6', SYS: 'RST(1)', I2C: 'I2C_SCL_2', SPI: 'SCK, SCK_1', CMP: 'CMP1_P0' } },
  { pin: 'PC6', func: { T1: 'CH1_2, CH3_7, CH3_8, CH3N_3', UART: 'URX1_6, UCTS1_1, UCTS1_3', I2C: 'I2C_SDA_2', SPI: 'MOSI, MOSI_1' } },
  { pin: 'PC7', func: { T1: 'CH2_2, CH2_3, CH4_7, CH4_8', TIM: 'CH2_3', UART: 'UCTS1_6, UCTS1_7, URTS1_1, URTS1_3', SPI: 'MISO, MISO_1, MISO_6' } },
  { pin: 'PD0', func: { T1: 'CH1N, CH1N_1, CH3N_4, CH3N_5, CH3N_6', UART: 'UTX1_2', I2C: 'I2C_SDA_1', OPA: 'OPA_N1' } },
  { pin: 'PD1', func: { ADC: 'A_IETR', T1: 'CH4_4, CH4_5, CH3N, CH3N_1, CH3N_2', UART: 'UTX1_4, URX1_2, URX1_5, URX2_5', SYS: 'SWIO, SWDIO', I2C: 'I2C_SCL_1, I2C_SDA_4', OPA: 'OPA_P3' } },
  { pin: 'PD2', func: { ADC: 'A_IN3', T1: 'CH1, CH1_1, CH2N_3', TIM: 'CH3_2', UART: 'UCTS1_8, UTX2_3', SPI: 'SCK_2', CMP: 'CMP1_P2' } },
  { pin: 'PD3', func: { ADC: 'A_IN4, A_RETR', T1: 'CH4_2', TIM: 'CH1_ETR_7, CH2, CH2_1', UART: 'UCTS1, URTS1_8, URX2_3', SPI: 'NSS_4, MOSI_2', OPA: 'OPA_P2' } },
  { pin: 'PD4', func: { ADC: 'A_IN7', T1: 'CH4_3, ETR_1, ETR_4, ETR_5, ETR_6', TIM: 'CH1_ETR, CH2_7', UART: 'URTS1_9', SPI: 'SCK_4', OPA: 'OPA_OUT0' } },
  { pin: 'PD5', func: { ADC: 'A_IN5', TIM: 'CH4_3', UART: 'UTX1, URX1_1, UCTS1_9', SPI: 'MISO_4', CMP: 'CMP1_N1' } },
  { pin: 'PD6', func: { ADC: 'A_IN6', TIM: 'CH3_3', UART: 'UTX1_1, URX1', SPI: 'MOSI_4' } },
  { pin: 'PD7', func: { TIM: 'CH4, CH4_1', UART: 'UCTS1_4, UCTS1_5', SYS: 'RST', OPA: 'OPA_P1' } }
];
alternativePinFunctionsByChip.CH32V203 = [
  { pin: 'PA0', func: { ADC: 'A_IN0', TIM: 'T2_CH1, T2_ETR, T2_CH1_2, T2_ETR_2, T5_CH1', UART: 'UART2_CTS', SYS: 'WKUP' } },
  { pin: 'PA1', func: { ADC: 'A_IN1', TIM: 'T2_CH2, T2_CH2_2, T5_CH2', UART: 'UART2_RTS' } },
  { pin: 'PA2', func: { ADC: 'A_IN2', TIM: 'T2_CH3, T2_CH3_1, T5_CH3', UART: 'UART2_TX', OPA: 'OPA2_OUT0' } },
  { pin: 'PA3', func: { ADC: 'A_IN3', TIM: 'T2_CH4, T2_CH4_1, T5_CH4', UART: 'UART2_RX', OPA: 'OPA1_OUT0' } },
  { pin: 'PA4', func: { ADC: 'A_IN4', UART: 'UART2_CK', SPI: 'SPI1_NSS', OPA: 'OPA2_OUT1' } },
  { pin: 'PA5', func: { ADC: 'A_IN5', UART: 'UART4_TX_1', SPI: 'SPI1_SCK', OPA: 'OPA2_CH1N' } },
  { pin: 'PA6', func: { ADC: 'A_IN6', T1: 'T1_BKIN_1', TIM: 'T3_CH1', UART: 'UART4_CK_1', SPI: 'SPI1_MISO', OPA: 'OPA1_CH1N' } },
  { pin: 'PA7', func: { ADC: 'A_IN7', T1: 'T1_CH1N_1', TIM: 'T3_CH2', UART: 'UART4_CTS_1', SPI: 'SPI1_MOSI', OPA: 'OPA2_CH1P' } },
  { pin: 'PA8', func: { T1: 'T1_CH1, T1_CH1_1', UART: 'UART1_CK, UART1_CK_1', SYS: 'MCO' } },
  { pin: 'PA9', func: { T1: 'T1_CH2, T1_CH2_1', UART: 'UART1_TX' } },
  { pin: 'PA10', func: { T1: 'T1_CH3, T1_CH3_1', UART: 'UART1_RX' } },
  { pin: 'PA11', func: { T1: 'T1_CH4, T1_CH4_1', UART: 'UART1_CTS, UART1_CTS_1', USB: 'USBDM', CAN: 'CAN1_RX' } },
  { pin: 'PA12', func: { T1: 'T1_ETR, T1_ETR_1', UART: 'UART1_RTS, UART1_RTS_1', USB: 'USBDP', CAN: 'CAN1_TX' } },
  { pin: 'PA13', func: { SYS: 'SWDIO' } },
  { pin: 'PA14', func: { SYS: 'SWCLK' } },
  { pin: 'PA15', func: { TIM: 'T2_CH1_1, T2_ETR_1, T2_CH1_3, T2_ETR_3', UART: 'UART4_RTS_1', SPI: 'SPI1_NSS_1' } },
  { pin: 'PB0', func: { ADC: 'A_IN8', T1: 'T1_CH2N_1', TIM: 'T3_CH3, T3_CH3_2', UART: 'UART4_TX_1, UART4_TX', OPA: 'OPA1_CH1P' } },
  { pin: 'PB1', func: { ADC: 'A_IN9', T1: 'T1_CH3N_1', TIM: 'T3_CH4, T3_CH4_2', UART: 'UART4_RX_1, UART4_RX', OPA: 'OPA1_OUT1' } },
  { pin: 'PB2', func: { UART: 'UART4_CK', SYS: 'BOOT1' } },
  { pin: 'PB3', func: { TIM: 'T2_CH2_1, T2_CH2_3', UART: 'UART4_CTS', SPI: 'SPI1_SCK_1' } },
  { pin: 'PB4', func: { TIM: 'T3_CH1_2', UART: 'UART4_RTS', SPI: 'SPI1_MISO_1' } },
  { pin: 'PB5', func: { TIM: 'T3_CH2_2', UART: 'UART4_RX_1', I2C: 'I2C1_SMBA', SPI: 'SPI1_MOSI_1' } },
  { pin: 'PB6', func: { TIM: 'T4_CH1', UART: 'UART1_TX_1', USB: 'USBFS_DM', I2C: 'I2C1_SCL' } },
  { pin: 'PB7', func: { TIM: 'T4_CH2', UART: 'UART1_RX_1', USB: 'USBFS_DP', I2C: 'I2C1_SDA' } },
  { pin: 'PB8', func: { TIM: 'T4_CH3', I2C: 'I2C1_SCL_1', CAN: 'CAN1_RX_2' } },
  { pin: 'PB9', func: { TIM: 'T4_CH4', I2C: 'I2C1_SDA_1', CAN: 'CAN1_TX_2' } },
  { pin: 'PB10', func: { TIM: 'T2_CH3_2, T2_CH3_3', UART: 'UART3_TX', I2C: 'I2C2_SCL', OPA: 'OPA2_CH0N' } },
  { pin: 'PB11', func: { TIM: 'T2_CH4_2, T2_CH4_3', UART: 'UART3_RX', I2C: 'I2C2_SDA', OPA: 'OPA1_CH0N' } },
  { pin: 'PB12', func: { T1: 'T1_BKIN', UART: 'UART3_CK', I2C: 'I2C2_SMBA', SPI: 'SPI2_NSS' } },
  { pin: 'PB13', func: { T1: 'T1_CH1N', UART: 'UART3_CTS, UART3_CTS_1', SPI: 'SPI2_SCK' } },
  { pin: 'PB14', func: { T1: 'T1_CH2N', UART: 'UART3_RTS, UART3_RTS_1', SPI: 'SPI2_MISO', OPA: 'OPA2_CH0P' } },
  { pin: 'PB15', func: { T1: 'T1_CH3N', SPI: 'SPI2_MOSI', OPA: 'OPA1_CH0P' } },
  { pin: 'PC0', func: { ADC: 'A_IN10' } },
  { pin: 'PC1', func: { ADC: 'A_IN11' } },
  { pin: 'PC2', func: { ADC: 'A_IN12' } },
  { pin: 'PC3', func: { ADC: 'A_IN13' } },
  { pin: 'PC4', func: { ADC: 'A_IN14' } },
  { pin: 'PC5', func: { ADC: 'A_IN15' } },
  { pin: 'PC6', func: { TIM: 'T3_CH1_3', ETH: 'RXP' } },
  { pin: 'PC7', func: { TIM: 'T3_CH2_3', ETH: 'RXN' } },
  { pin: 'PC8', func: { TIM: 'T3_CH3_3', ETH: 'TXP' } },
  { pin: 'PC9', func: { TIM: 'T3_CH4_3', ETH: 'TXN' } },
  { pin: 'PC10', func: { UART: 'UART4_TX, UART3_TX_1' } },
  { pin: 'PC11', func: { UART: 'UART4_RX, UART3_RX_1' } },
  { pin: 'PC12', func: { UART: 'UART3_CK_1' } },
  { pin: 'PC13', func: { SYS: 'TAMPER_RTC' } },
  { pin: 'PC14', func: { SYS: 'OSC32_IN' } },
  { pin: 'PC15', func: { SYS: 'OSC32_OUT' } },
  { pin: 'PD0', func: { SYS: 'OSC_IN' } },
  { pin: 'PD1', func: { SYS: 'OSC_OUT' } },
  { pin: 'PD2', func: { TIM: 'T3_ETR, T3_ETR_2, T3_ETR_3' } }
];
alternativePinFunctionsByChip['CH32V3xx'] = [
  { pin: 'PA0', func: { 'ADC/DAC': 'A_IN0', T1: 'T8_ETR, T8_ETR_1', TIM: 'T2_CH1_ETR, T2_CH1_ETR_2, T5_CH1', UART: 'USART2_CTS', SYS: 'WKUP', ETH: 'MII_CRS_WKUP, RGMII_RXD2', OPA: 'OPA4_OUT0' } },
  { pin: 'PA1', func: { 'ADC/DAC': 'A_IN1', T1: 'T9_CH1, T9_ETR, T9_CH1_ETR_1', TIM: 'T2_CH2, T2_CH2_2, T5_CH2', UART: 'USART2_RTS', ETH: 'MII_RX_CLK, RMII_REF_CLK, RGMII_RXD3', OPA: 'OPA3_OUT0' } },
  { pin: 'PA2', func: { 'ADC/DAC': 'A_IN2', T1: 'T9_CH1, T9_ETR, T9_CH1_ETR_1', TIM: 'T2_CH3, T2_CH3_1, T5_CH3', UART: 'USART2_TX', ETH: 'MII_MDC, RMII_MDC, RGMII_GTXC', OPA: 'OPA2_OUT0' } },
  { pin: 'PA3', func: { 'ADC/DAC': 'A_IN3', T1: 'T9_CH2, T9_CH2_1', TIM: 'T2_CH4, T2_CH4_1, T5_CH4', UART: 'USART2_RX', ETH: 'MII_COL, RGMII_TXEN', OPA: 'OPA1_OUT0' } },
  { pin: 'PA4', func: { 'ADC/DAC': 'A_IN4, DAC_OUT1', T1: 'T9_CH3, T9_CH3_1', UART: 'USART2_CK', 'SPI/I2S': 'SPI1_NSS, SPI3_NSS, I2S3_WS', DVP: 'DVP_HSYNC' } },
  { pin: 'PA5', func: { 'ADC/DAC': 'A_IN5, DAC_OUT2', T1: 'T10_CH1N_1', UART: 'USART1_CTS_2, USART1_CK_3', 'SPI/I2S': 'SPI1_SCK', DVP: 'DVP_VSYNC', OPA: 'OPA2_CH1N' } },
  { pin: 'PA6', func: { 'ADC/DAC': 'A_IN6', T1: 'TIM1_BKIN_1, T8_BKIN, T10_CH2N_1', TIM: 'T3_CH1', UART: 'USART1_TX_3, UART7_TX_1', 'SPI/I2S': 'SPI1_MISO', DVP: 'DVP_PCLK', OPA: 'OPA1_CH1N' } },
  { pin: 'PA7', func: { 'ADC/DAC': 'A_IN7', T1: 'T1_CH1N_1, T8_CH1N, T10_CH3N_1', TIM: 'T3_CH2', UART: 'USART1_RX_3, UART7_RX_1', 'SPI/I2S': 'SPI1_MOSI', ETH: 'MII_RX_DV, RMII_CRS_DV, RGMII_TXD0', OPA: 'OPA2_CH1P' } },
  { pin: 'PA8', func: { T1: 'T1_CH1, T1_CH1_1', UART: 'USART1_CK, USART1_CK_1, USART1_RX_2', SYS: 'MCO' } },
  { pin: 'PA9', func: { T1: 'T1_CH2, T1_CH2_1', UART: 'USART1_TX', USB: 'OTG_FS_VBUS', DVP: 'DVP_D0' } },
  { pin: 'PA10', func: { T1: 'T1_CH3, T1_CH3_1', UART: 'USART1_RX, USART1_CK_2', USB: 'OTG_FS_ID', DVP: 'DVP_D1' } },
  { pin: 'PA11', func: { T1: 'T1_CH4, T1_CH4_1', UART: 'USART1_CTS, USART1_CTS_1', USB: 'OTG_FS_DM', CAN: 'CAN1_RX' } },
  { pin: 'PA12', func: { T1: 'T1_ETR, T1_ETR_1', TIM: 'T10_CH1N', UART: 'USART1_RTS, USART1_RTS_1', USB: 'OTG_FS_DP', CAN: 'CAN1_TX' } },
  { pin: 'PA13', func: { T1: 'T8_CH1N_1, T10_CH2N', UART: 'USART3_TX_2', SYS: 'SWDIO' } },
  { pin: 'PA14', func: { T1: 'T8_CH2N_1, T10_CH3N', UART: 'UART8_TX_1, USART3_RX_2', SYS: 'SWCLK' } },
  { pin: 'PA15', func: { T1: 'T8_CH3N_1', TIM: 'T2_CH1_ETR_1, T2_CH1_ETR_3', UART: 'UART8_RX_1', 'SPI/I2S': 'SPI1_NSS, SPI3_NSS, I2S3_WS' } },
  { pin: 'PB0', func: { 'ADC/DAC': 'A_IN8', T1: 'T1_CH2N_1, T8_CH2N, T9_CH1N_1', TIM: 'T3_CH3, T3_CH3_2', UART: 'UART4_TX_1', ETH: 'RGMII_TXD3, MII_RXD2', OPA: 'OPA1_CH1P' } },
  { pin: 'PB1', func: { 'ADC/DAC': 'A_IN9', T1: 'T1_CH3N_1, T8_CH3N, T9_CH2N_1', TIM: 'T3_CH4, T3_CH4_2', UART: 'UART4_RX_1', ETH: 'MII_RXD3, RGMII_125IN', OPA: 'OPA4_CH0N' } },
  { pin: 'PB2', func: { T1: 'T9_CH3N_1', SYS: 'BOOT1', OPA: 'OPA3_CH0N' } },
  { pin: 'PB3', func: { T1: 'T10_CH1_1', TIM: 'T2_CH2_1, T2_CH2_3', 'SPI/I2S': 'SPI1_SCK, SPI3_SCK, I2S3_CK', DVP: 'DVP_D5' } },
  { pin: 'PB4', func: { T1: 'T10_CH2_1', TIM: 'T3_CH1_2', UART: 'UART5_TX_1', 'SPI/I2S': 'SPI1_MISO, SPI3_MISO' } },
  { pin: 'PB5', func: { T1: 'T10_CH3_1', TIM: 'T3_CH2_2', UART: 'UART5_RX_1', I2C: 'I2C1_SMBA', 'SPI/I2S': 'SPI1_MOSI, SPI3_MOSI, I2S3_SD', ETH: 'MII_PPS_OUT, RMII_PPS_OUT', CAN: 'CAN2_RX' } },
  { pin: 'PB6', func: { T1: 'T8_CH1N, T4_CH1', UART: 'USART1_TX_1', USB: 'USBFS_DM, USBHS_DM', I2C: 'I2C1_SCL', DVP: 'DVP_D5', CAN: 'CAN2_TX' } },
  { pin: 'PB7', func: { T1: 'T8_CH2N_1', TIM: 'T4_CH2', UART: 'USART1_RX_1', USB: 'USBFS_DP, USBHS_DP', I2C: 'I2C1_SDA', 'FSMC/SDIO': 'FSMC_NADV' } },
  { pin: 'PB8', func: { T1: 'T8_CH3_1, T10_CH1', TIM: 'T4_CH3', UART: 'UART6_TX_1', I2C: 'I2C1_SCL', ETH: 'MII_TXD3', 'FSMC/SDIO': 'SDIO_D4', DVP: 'DVP_D6', CAN: 'CAN1_RX' } },
  { pin: 'PB9', func: { T1: 'T8_BKIN_1, T10_CH2', TIM: 'T4_CH4', UART: 'UART6_RX_1', I2C: 'I2C1_SDA', 'FSMC/SDIO': 'SDIO_D5', DVP: 'DVP_D7', CAN: 'CAN1_TX' } },
  { pin: 'PB10', func: { T1: 'T10_BKIN_1', TIM: 'T2_CH3_2, T2_CH3_3', UART: 'USART3_TX', I2C: 'I2C2_SCL', ETH: 'MII_RX_ER', OPA: 'OPA2_CH0N' } },
  { pin: 'PB11', func: { T1: 'T10_ETR_1', TIM: 'T2_CH4_2, T2_CH4_3', UART: 'USART3_RX', I2C: 'I2C2_SDA', ETH: 'MII_TX_EN, RMII_TX_EN', OPA: 'OPA1_CH0N' } },
  { pin: 'PB12', func: { T1: 'T1_BKIN', UART: 'USART3_CK', I2C: 'I2C2_SMBA', 'SPI/I2S': 'SPI2_NSS, I2S2_WS', ETH: 'MII_TXD0, RMII_TXD0', OPA: 'OPA4_CH0P', CAN: 'CAN2_RX' } },
  { pin: 'PB13', func: { T1: 'T1_CH1N', UART: 'USART3_CTS, USART3_CTS_1', 'SPI/I2S': 'SPI2_SCK, I2S2_CK', ETH: 'MII_TXD1, RMII_TXD1', OPA: 'OPA3_CH0P', CAN: 'CAN2_TX' } },
  { pin: 'PB14', func: { T1: 'T1_CH2N', UART: 'USART3_RTS, USART3_RTS_1', SPI: 'SPI2_MISO', 'FSMC/SDIO': 'SDIO_D0', OPA: 'OPA2_CH0P' } },
  { pin: 'PB15', func: { T1: 'T1_CH3N', UART: 'USART1_TX_2', 'SPI/I2S': 'SPI2_MOSI, I2S2_SD', 'FSMC/SDIO': 'SDIO_D1', OPA: 'OPA1_CH0P' } },
  { pin: 'PC0', func: { 'ADC/DAC': 'A_IN10', T1: 'T9_CH1N', UART: 'UART6_TX', ETH: 'RGMII_RXC' } },
  { pin: 'PC1', func: { 'ADC/DAC': 'A_IN11', T1: 'T9_CH2N', UART: 'UART6_RX', ETH: 'MII_MDIO, RMII_MDIO, RGMII_RXCTL' } },
  { pin: 'PC2', func: { 'ADC/DAC': 'A_IN12', T1: 'T9_CH3N', UART: 'UART7_TX', ETH: 'MII_TXD2, RGMII_RXD0', OPA: 'OPA3_CH1N' } },
  { pin: 'PC3', func: { 'ADC/DAC': 'A_IN13', T1: 'T10_CH3', UART: 'UART7_RX', ETH: 'MII_TX_CLK, RGMII_RXD1', OPA: 'OPA4_CH1N' } },
  { pin: 'PC4', func: { 'ADC/DAC': 'A_IN14', T1: 'T9_CH4', UART: 'USART1_CTS_3, UART8_TX', ETH: 'MII_RXD0, RMII_RXD0, RGMII_TXD1', OPA: 'OPA4_CH1P' } },
  { pin: 'PC5', func: { 'ADC/DAC': 'A_IN15', T1: 'T9_BKIN', UART: 'USART1_RTS_3, UART8_RX', ETH: 'MII_RXD1, RMII_RXD1, RGMII_TXD2', OPA: 'OPA3_CH1P' } },
  { pin: 'PC6', func: { T1: 'T8_CH1', TIM: 'T3_CH1_3', 'SPI/I2S': 'I2S2_MCK', ETH: 'RXP', 'FSMC/SDIO': 'SDIO_D6' } },
  { pin: 'PC7', func: { T1: 'T8_CH2', TIM: 'T3_CH2_3', 'SPI/I2S': 'I2S3_MCK', ETH: 'RXN', 'FSMC/SDIO': 'SDIO_D7' } },
  { pin: 'PC8', func: { T1: 'T8_CH3', TIM: 'T3_CH3_3', ETH: 'TXP', 'FSMC/SDIO': 'SDIO_D0', DVP: 'DVP_D2' } },
  { pin: 'PC9', func: { T1: 'T8_CH4', TIM: 'T3_CH4_3', ETH: 'TXN', 'FSMC/SDIO': 'SDIO_D1', DVP: 'DVP_D3' } },
  { pin: 'PC10', func: { T1: 'T10_ETR', UART: 'USART3_TX_1, UART4_TX', 'SPI/I2S': 'SPI3_SCK, I2S3_CK', 'FSMC/SDIO': 'SDIO_D2', DVP: 'DVP_D8' } },
  { pin: 'PC11', func: { T1: 'T10_CH4', UART: 'USART3_RX_1, UART4_RX', 'SPI/I2S': 'SPI3_MISO', 'FSMC/SDIO': 'SDIO_D3', DVP: 'DVP_D4' } },
  { pin: 'PC12', func: { T1: 'T10_BKIN', UART: 'USART3_CK_1, UART5_TX', 'SPI/I2S': 'SPI3_MOSI, I2S3_SD', 'FSMC/SDIO': 'SDIO_CK', DVP: 'DVP_D9' } },
  { pin: 'PC13', func: { T1: 'T8_CH4_1', SYS: 'TAMPER_RTC' } },
  { pin: 'PC14', func: { T1: 'T9_CH4_1', SYS: 'OSC32_IN' } },
  { pin: 'PC15', func: { T1: 'T10_CH4_1', SYS: 'OSC32_OUT' } },
  { pin: 'PD0', func: { T1: 'T10_ETR_2', SYS: 'OSC_IN', 'FSMC/SDIO': 'FSMC_D2', CAN: 'CAN1_RX' } },
  { pin: 'PD1', func: { T1: 'T10_CH1_2', SYS: 'OSC_OUT', 'FSMC/SDIO': 'FSMC_D3', CAN: 'CAN1_TX' } },
  { pin: 'PD2', func: { TIM: 'T3_ETR, T3_ETR_2, T3_ETR_3', UART: 'UART5_RX', 'FSMC/SDIO': 'SDIO_CMD, FSMC_NADV', DVP: 'DVP_D11' } },
  { pin: 'PD3', func: { T1: 'T10_CH2_2', UART: 'USART2_CTS_1', 'FSMC/SDIO': 'FSMC_CLK' } },
  { pin: 'PD4', func: { UART: 'USART2_RTS_1', 'FSMC/SDIO': 'FSMC_NOE' } },
  { pin: 'PD5', func: { T1: 'T10_CH3_2', UART: 'USART2_TX_1', 'FSMC/SDIO': 'FSMC_NWE' } },
  { pin: 'PD6', func: { UART: 'USART2_RX_1', 'FSMC/SDIO': 'FSMC_NWAIT', DVP: 'DVP_D10' } },
  { pin: 'PD7', func: { T1: 'T10_CH4_2', UART: 'USART2_CK_1', 'FSMC/SDIO': 'FSMC_NE1, FSMC_NCE2' } },
  { pin: 'PD8', func: { T1: 'T9_CH1N_2', UART: 'USART3_TX_3', ETH: 'MII_RX_DV, RMII_CRS_DV', 'FSMC/SDIO': 'FSMC_D13' } },
  { pin: 'PD9', func: { T1: 'T9_CH1_ETR_2', UART: 'USART3_RX_3', ETH: 'MII_RXD0, RMII_RXD0', 'FSMC/SDIO': 'FSMC_D14' } },
  { pin: 'PD10', func: { T1: 'T9_CH2N_2', UART: 'USART3_CK_3, USART3_CK_2', ETH: 'MII_RXD1, RMII_RXD1', 'FSMC/SDIO': 'FSMC_D15' } },
  { pin: 'PD11', func: { T1: 'T9_CH2_2', UART: 'USART3_CTS_3, USART3_CTS_2', ETH: 'MII_RXD2', 'FSMC/SDIO': 'FSMC_A16' } },
  { pin: 'PD12', func: { T1: 'T9_CH3N_2', TIM: 'T4_CH1_1', UART: 'USART3_RTS_3, USART3_RTS_2', ETH: 'MII_RXD3', 'FSMC/SDIO': 'FSMC_A17' } },
  { pin: 'PD13', func: { T1: 'T9_CH3_2', TIM: 'T4_CH2_1', 'FSMC/SDIO': 'FSMC_A18' } },
  { pin: 'PD14', func: { T1: 'T9_BKIN_2', TIM: 'T4_CH3_1', 'FSMC/SDIO': 'FSMC_D0' } },
  { pin: 'PD15', func: { T1: 'T9_CH4_2', TIM: 'T4_CH4_1', 'FSMC/SDIO': 'FSMC_D1' } },
  { pin: 'PE0', func: { TIM: 'T4_ETR, T4_ETR_1', UART: 'UART4_TX_2', 'FSMC/SDIO': 'FSMC_NBL0' } },
  { pin: 'PE1', func: { UART: 'UART4_RX_2', 'FSMC/SDIO': 'FSMC_NBL1' } },
  { pin: 'PE2', func: { T1: 'T10_BKIN_2', 'FSMC/SDIO': 'FSMC_A23' } },
  { pin: 'PE3', func: { T1: 'T10_CH1N_2', 'FSMC/SDIO': 'FSMC_A19' } },
  { pin: 'PE4', func: { T1: 'T10_CH2N_2', 'FSMC/SDIO': 'FSMC_A20' } },
  { pin: 'PE5', func: { T1: 'T10_CH3N_2', 'FSMC/SDIO': 'FSMC_A21' } },
  { pin: 'PE6', func: { 'FSMC/SDIO': 'FSMC_A22' } },
  { pin: 'PE7', func: { T1: 'T1_ETR_3', 'FSMC/SDIO': 'FSMC_D4', OPA: 'OPA3_OUT1' } },
  { pin: 'PE8', func: { T1: 'T1_CH1N_3', UART: 'UART5_TX_2', 'FSMC/SDIO': 'FSMC_D5', OPA: 'OPA4_OUT1' } },
  { pin: 'PE9', func: { T1: 'T1_CH1_3', UART: 'UART5_RX_2', 'FSMC/SDIO': 'FSMC_D6' } },
  { pin: 'PE10', func: { T1: 'T1_CH2N_3', UART: 'UART6_TX_2', 'FSMC/SDIO': 'FSMC_D7' } },
  { pin: 'PE11', func: { T1: 'T1_CH2_3', UART: 'UART6_RX_2', 'FSMC/SDIO': 'FSMC_D8' } },
  { pin: 'PE12', func: { T1: 'T1_CH3N_3', UART: 'UART7_TX_2', 'FSMC/SDIO': 'FSMC_D9' } },
  { pin: 'PE13', func: { T1: 'T1_CH3_3', UART: 'UART7_RX_2', 'FSMC/SDIO': 'FSMC_D10' } },
  { pin: 'PE14', func: { T1: 'T1_CH4_3', UART: 'UART8_TX_2', 'FSMC/SDIO': 'FSMC_D11', OPA: 'OPA2_OUT1' } },
  { pin: 'PE15', func: { T1: 'BKIN_3', UART: 'UART8_RX_2', 'FSMC/SDIO': 'FSMC_D12', OPA: 'OPA1_OUT1' } }
];
alternativePinFunctionsByChip['CH32V4xx'] = [
  { pin: 'PA0', func: { 'ADC/DAC': 'A_IN0', 'TIM1/8': 'TIM8_ETR, TIM8_ETR_1', 'TIM2/3/4/5': 'TIM2_CH1_ETR, TIM2_CH1_ETR_2, TIM5_CH1', 'USART1/2/3/4/5': 'USART2_CTS', SYS: 'WKUP' } },
  { pin: 'PA1', func: { 'ADC/DAC': 'A_IN1', 'TIM2/3/4/5': 'TIM2_CH2, TIM2_CH2_2, TIM5_CH2', 'USART1/2/3/4/5': 'USART2_RTS', LTDC: 'LTDC_R4, LTDC_R4_1' } },
  { pin: 'PA2', func: { 'ADC/DAC': 'A_IN2', 'TIM1/8': 'TIM9_CH1, TIM9_ETR, TIM9_CH1_ETR_1', 'TIM2/3/4/5': 'TIM2_CH3, TIM2_CH3_1, TIM5_CH3', 'USART1/2/3/4/5': 'USART2_TX', LTDC: 'LTDC_R5, LTDC_R5_1' } },
  { pin: 'PA3', func: { 'ADC/DAC': 'A_IN3', 'TIM1/8': 'TIM9_CH2, TIM9_CH2_1', 'TIM2/3/4/5': 'TIM2_CH4, TIM2_CH4_1, TIM5_CH4', 'USART1/2/3/4/5': 'USART2_RX', LTDC: 'LTDC_R6, LTDC_R6_1' } },
  { pin: 'PA4', func: { 'ADC/DAC': 'A_IN4, DAC1_OUT', 'TIM1/8': 'TIM9_CH3, TIM9_CH3_1', 'USART1/2/3/4/5': 'USART2_CK', 'USART6/7/8/9/10': 'USART9_TX_1', 'SPI/I2S': 'SPI1_NSS, SPI3_NSS_1, I2S3_WS_1', LTDC: 'LTDC_G5_1', DVP: 'DVP_HSYNC, DVP_HSYNC_1' } },
  { pin: 'PA5', func: { 'ADC/DAC': 'A_IN5, DAC2_OUT', 'TIM1/8': 'TIM10_CH1N_1', 'USART1/2/3/4/5': 'USART1_CTS_2, USART1_CK_3', 'USART6/7/8/9/10': 'USART6_CK_3, USART9_RX_1', 'SPI/I2S': 'SPI1_SCK', DVP: 'DVP_VSYNC, DVP_VSYNC_1', OPA: 'OPA_N2' } },
  { pin: 'PA6', func: { 'ADC/DAC': 'A_IN6', 'TIM1/8': 'TIM1_BKIN_1, TIM8_BKIN, TIM10_CH2N_1', 'TIM2/3/4/5': 'TIM3_CH1', 'USART1/2/3/4/5': 'USART1_TX_3', 'USART6/7/8/9/10': 'USART7_TX_1', 'SPI/I2S': 'SPI1_MISO', DVP: 'DVP_PCLK, DVP_PCLK_1', OPA: 'OPA_P2' } },
  { pin: 'PA7', func: { 'ADC/DAC': 'A_IN7', 'TIM1/8': 'TIM1_CH1N_1, TIM8_CH1N, TIM10_CH3N_1, TIM1_CH4_3', 'TIM2/3/4/5': 'TIM3_CH2', 'USART1/2/3/4/5': 'USART1_RX_3', 'USART6/7/8/9/10': 'USART7_RX_1, USART8_CK', 'SPI/I2S': 'SPI1_MOSI', ETH: 'MII_RX_DV, RMII_CRS_DV, RGMII_TXD0', LTDC: 'LTDC_R7, LTDC_R7_1', OPA: 'OPA_OUT1' } },
  { pin: 'PA8', func: { 'TIM1/8': 'TIM1_CH1, TIM1_CH1_1', 'USART1/2/3/4/5': 'USART1_CK, USART1_CK_1, USART1_RX_2', 'USART6/7/8/9/10': 'USART7_CK_2, USART7_CK_3', SYS: 'MCO', LTDC: 'LTDC_B4, LTDC_B4_1', DVP: 'DVP_D2, DVP_D2_1' } },
  { pin: 'PA9', func: { 'TIM1/8': 'TIM1_CH2, TIM1_CH2_1', 'USART1/2/3/4/5': 'USART1_TX', 'USART6/7/8/9/10': 'USART7_TX_2, USART7_TX_3', USB: 'OTG_FS_VBUS', 'FSMC/SDIO': 'SDIO_D6_1', LTDC: 'LTDC_DE_1', DVP: 'DVP_D0, DVP_D0_1' } },
  { pin: 'PA10', func: { 'TIM1/8': 'TIM1_CH3, TIM1_CH3_1', 'USART1/2/3/4/5': 'USART1_RX, USART1_CK_2', 'USART6/7/8/9/10': 'USART7_RX_2, USART7_RX_3', USB: 'OTG_FS_ID', 'FSMC/SDIO': 'SDIO_D7_1', LTDC: 'LTDC_CLK_1', DVP: 'DVP_D1, DVP_D1_1' } },
  { pin: 'PA11', func: { 'TIM1/8': 'TIM1_CH4, TIM1_CH4_1', 'USART1/2/3/4/5': 'USART1_CTS, USART1_CTS_1', USB: 'USB1_DM', CAN: 'CAN_RX' } },
  { pin: 'PA12', func: { 'TIM1/8': 'TIM1_ETR, TIM1_ETR_1', 'USART1/2/3/4/5': 'USART1_RTS, USART1_RTS_1', USB: 'USB1_DP', CAN: 'CAN_TX' } },
  { pin: 'PA13', func: { 'TIM1/8': 'TIM8_CH1N_1', 'USART1/2/3/4/5': 'USART3_TX_2, USART4_CTS', 'USART6/7/8/9/10': 'USART6_CK_2', SYS: 'SWDIO, SWIO', LTDC: 'LTDC_B5, LTDC_B5_1' } },
  { pin: 'PA14', func: { 'TIM1/8': 'TIM8_CH2N_1', 'USART1/2/3/4/5': 'USART3_RX_2', 'USART6/7/8/9/10': 'USART6_CTS_2, USART8_TX_1', SYS: 'SWCLK', LTDC: 'LTDC_B6, LTDC_B6_1' } },
  { pin: 'PA15', func: { 'TIM1/8': 'TIM8_CH3N_1', 'TIM2/3/4/5': 'TIM2_CH1_1, TIM2_ETR_1, TIM2_CH1_3, TIM2_ETR_3', 'USART6/7/8/9/10': 'USART6_RTS_2, USART8_RX_1', 'SPI/I2S': 'SPI1_NSS_1, SPI3_NSS, I2S3_WS', LTDC: 'LTDC_B7, LTDC_B7_1' } },
  { pin: 'PB0', func: { 'ADC/DAC': 'A_IN8', 'TIM1/8': 'TIM1_CH2N_1, TIM8_CH2N', 'TIM2/3/4/5': 'TIM3_CH3, TIM3_CH3_2', 'USART1/2/3/4/5': 'USART4_TX_1', 'USART6/7/8/9/10': 'USART6_CK, USART7_CK_1', LTDC: 'LTDC_G2, LTDC_G2_1' } },
  { pin: 'PB1', func: { 'ADC/DAC': 'A_IN9', 'TIM1/8': 'TIM1_CH3N_1, TIM8_CH3N', 'TIM2/3/4/5': 'TIM3_CH4, TIM3_CH4_2', 'USART1/2/3/4/5': 'USART4_RX_1, USART5_RTS_2, USART5_RTS_3', 'USART6/7/8/9/10': 'USART8_RTS, USART9_TX', LTDC: 'LTDC_G3, LTDC_G3_1', OPA: 'OPA_OUT2' } },
  { pin: 'PB2', func: { 'USART1/2/3/4/5': 'USART4_CK_1, USART5_CK_2, USART5_CK_3', 'USART6/7/8/9/10': 'USART6_CK, USART7_CK_1, USART8_CTS, USART9_RX', SYS: 'BOOT1', LTDC: 'LTDC_G4', OPA: 'OPA3_CH0N' } },
  { pin: 'PB3', func: { 'TIM2/3/4/5': 'TIM2_CH2_1, TIM2_CH2_3', 'USART1/2/3/4/5': 'USART5_CK_1, USART5_CTS', 'SPI/I2S': 'SPI1_SCK_1, SPI3_SCK, I2S3_CK', LTDC: 'LTDC_G4_1', DVP: 'DVP_D5, DVP_D5_1' } },
  { pin: 'PB4', func: { 'TIM2/3/4/5': 'TIM3_CH1_2', 'USART1/2/3/4/5': 'USART5_TX_1, USART5_RTS', 'I2C/I3C': 'I3C_SCL_1', 'SPI/I2S': 'SPI1_MISO_1, SPI3_MISO', LTDC: 'LTDC_HSYNC', DVP: 'DVP_D3_1' } },
  { pin: 'PB5', func: { 'TIM2/3/4/5': 'TIM3_CH2_2', 'USART1/2/3/4/5': 'USART5_CK, USART5_RX_1', 'USART6/7/8/9/10': 'USART6_CK_1', 'I2C/I3C': 'I2C_SMBA, I3C_SDA_1', 'SPI/I2S': 'SPI1_MOSI, SPI3_MOSI, I2S3_SD', LTDC: 'LTDC_VSYNC', DVP: 'DVP_D10_1' } },
  { pin: 'PB6', func: { 'TIM1/8': 'TIM8_CH1_1', 'TIM2/3/4/5': 'TIM4_CH1', 'USART1/2/3/4/5': 'USART1_TX_1', 'USART6/7/8/9/10': 'USART7_CTS_2', 'I2C/I3C': 'I2C_SCL', USB: 'USB2_DM', 'FSMC/SDIO': 'FSMC_NADV', DVP: 'DVP_D5' } },
  { pin: 'PB7', func: { 'TIM1/8': 'TIM8_CH2_1', 'TIM2/3/4/5': 'TIM4_CH2', 'USART1/2/3/4/5': 'USART1_RX_1', 'USART6/7/8/9/10': 'USART7_RTS_2', 'I2C/I3C': 'I2C_SDA', USB: 'USB2_DP', 'FSMC/SDIO': 'FSMC_NADV_1' } },
  { pin: 'PB8', func: { 'TIM1/8': 'TIM8_CH3_1, TIM1_CH3_3', 'TIM2/3/4/5': 'TIM4_CH3', 'USART1/2/3/4/5': 'USART4_CTS_2, USART4_CTS_3, USART5_CTS_1', 'USART6/7/8/9/10': 'USART6_TX_1, USART10_TX_1', 'I2C/I3C': 'I2C_SCL_1', 'FSMC/SDIO': 'SDIO_D4, SDIO_D4_1', LTDC: 'LTDC_HSYNC_1', DVP: 'DVP_D6, DVP_D6_1', CAN: 'CAN_RX_2' } },
  { pin: 'PB9', func: { 'TIM1/8': 'TIM8_BKIN_1', 'TIM2/3/4/5': 'TIM4_CH4', 'USART1/2/3/4/5': 'USART4_RTS_2, USART4_RTS_3, USART5_RTS_1', 'USART6/7/8/9/10': 'USART6_RX_1, USART10_RX_1', 'I2C/I3C': 'I2C_SDA_1', 'FSMC/SDIO': 'SDIO_D5, SDIO_D5_1', LTDC: 'LTDC_VSYNC_1', DVP: 'DVP_D7, DVP_D7_1', CAN: 'CAN_TX_2' } },
  { pin: 'PB10', func: { 'TIM1/8': 'TIM1_BKIN_3', 'TIM2/3/4/5': 'TIM2_CH3_2, TIM2_CH3_3', 'USART1/2/3/4/5': 'USART3_TX', 'I2C/I3C': 'I3C_SCL', LTDC: 'LTDC_B3, LTDC_B3_1' } },
  { pin: 'PB11', func: { 'TIM2/3/4/5': 'TIM2_CH4_2, TIM2_CH4_3', 'USART1/2/3/4/5': 'USART3_RX', 'USART6/7/8/9/10': 'USART8_CK_2, USART8_CK_3', 'I2C/I3C': 'I3C_SDA', 'FSMC/SDIO': 'FSMC_D9, FSMC_D9_1', LTDC: 'LTDC_B2, LTDC_B2_1' } },
  { pin: 'PB12', func: { 'TIM1/8': 'TIM1_BKIN', 'USART1/2/3/4/5': 'USART3_CK', 'USART6/7/8/9/10': 'USART8_RTS_2, USART8_RTS_3', 'I2C/I3C': 'I2C_SMBA', 'SPI/I2S': 'SPI2_NSS, I2S2_WS', 'FSMC/SDIO': 'FSMC_D10, FSMC_D10_1', LTDC: 'LTDC_G6, LTDC_G6_1', OPA: 'OPA_P1', CAN: 'CAN2_RX' } },
  { pin: 'PB13', func: { 'TIM1/8': 'TIM1_CH1N', 'USART1/2/3/4/5': 'USART3_CTS, USART3_CTS_1', 'USART6/7/8/9/10': 'USART8_CTS_2, USART8_CTS_3', 'SPI/I2S': 'SPI2_SCK, I2S2_CK', 'FSMC/SDIO': 'FSMC_D11, FSMC_D11_1', LTDC: 'LTDC_G7, LTDC_G7_1', OPA: 'OPA_N1', CAN: 'CAN2_TX' } },
  { pin: 'PB14', func: { 'TIM1/8': 'TIM1_CH2N', 'USART1/2/3/4/5': 'USART3_RTS, USART3_RTS_1', 'USART6/7/8/9/10': 'USART8_RX_2, USART8_RX_3', 'SPI/I2S': 'SPI2_MISO', 'FSMC/SDIO': 'FSMC_D12, FSMC_D12_1, SDIO_D0, SDIO_D0_1', LTDC: 'LTDC_B0, LTDC_B0_1' } },
  { pin: 'PB15', func: { 'TIM1/8': 'TIM1_CH3N', 'USART1/2/3/4/5': 'USART1_TX_2', 'USART6/7/8/9/10': 'USART8_CK_1, USART8_TX_2, USART8_TX_3', 'SPI/I2S': 'SPI2_MOSI, I2S2_SD', 'FSMC/SDIO': 'SDIO_D1, SDIO_D1_1', LTDC: 'LTDC_B1, LTDC_B1_1' } },
  { pin: 'PC0', func: { 'ADC/DAC': 'A_IN10', 'USART6/7/8/9/10': 'USART6_TX, USART6_TX_3', LTDC: 'LTDC_R0, LTDC_R0_1' } },
  { pin: 'PC1', func: { 'ADC/DAC': 'A_IN11', 'USART6/7/8/9/10': 'USART6_RX, USART6_RX_3', LTDC: 'LTDC_R1, LTDC_R1_1' } },
  { pin: 'PC2', func: { 'ADC/DAC': 'A_IN12', 'USART6/7/8/9/10': 'USART7_CK, USART6_CTS, USART6_CTS_3', LTDC: 'LTDC_R2, LTDC_R2_1' } },
  { pin: 'PC3', func: { 'ADC/DAC': 'A_IN13', 'USART6/7/8/9/10': 'USART7_TX, USART6_RTS, USART6_RTS_3', LTDC: 'LTDC_R3, LTDC_R3_1' } },
  { pin: 'PC4', func: { 'ADC/DAC': 'A_IN14', 'USART1/2/3/4/5': 'USART1_CTS_3, USART4_CTS_1', 'USART6/7/8/9/10': 'USART7_CTS, USART7_CTS_1, USART8_TX', 'FSMC/SDIO': 'FSMC_D4_1', LTDC: 'LTDC_G0, LTDC_G0_1' } },
  { pin: 'PC5', func: { 'ADC/DAC': 'A_IN15', 'USART1/2/3/4/5': 'USART1_RTS_3, USART4_RTS_1', 'USART6/7/8/9/10': 'USART7_RTS, USART7_RTS_1, USART8_RX', LTDC: 'LTDC_G1, LTDC_G1_1' } },
  { pin: 'PC6', func: { 'TIM1/8': 'TIM8_CH1', 'TIM2/3/4/5': 'TIM3_CH1_3', 'SPI/I2S': 'I2S2_MCK', 'FSMC/SDIO': 'SDIO_D6' } },
  { pin: 'PC7', func: { 'TIM1/8': 'TIM8_CH2', 'TIM2/3/4/5': 'TIM3_CH2_3', 'SPI/I2S': 'I2S3_MCK', 'FSMC/SDIO': 'SDIO_D7' } },
  { pin: 'PC8', func: { 'TIM1/8': 'TIM8_CH3', 'TIM2/3/4/5': 'TIM3_CH3_3', 'USART6/7/8/9/10': 'USART7_CTS_3', 'FSMC/SDIO': 'SDIO_D0', DVP: 'DVP_D2' } },
  { pin: 'PC9', func: { 'TIM1/8': 'TIM8_CH4', 'TIM2/3/4/5': 'TIM3_CH4_3', 'USART6/7/8/9/10': 'USART7_RTS_3', 'FSMC/SDIO': 'SDIO_D1', DVP: 'DVP_D3' } },
  { pin: 'PC10', func: { 'USART1/2/3/4/5': 'USART3_TX_1, USART4_TX', 'SPI/I2S': 'SPI3_SCK_1, I2S3_CK_1', 'FSMC/SDIO': 'SDIO_D2, SDIO_D2_1', DVP: 'DVP_D8, DVP_D8_1' } },
  { pin: 'PC11', func: { 'USART1/2/3/4/5': 'USART3_RX_1, USART4_RX', 'SPI/I2S': 'SPI3_MISO_1', 'FSMC/SDIO': 'SDIO_D3, SDIO_D3_1', DVP: 'DVP_D4, DVP_D4_1' } },
  { pin: 'PC12', func: { 'USART1/2/3/4/5': 'USART3_CK_1, USART4_CK, USART5_TX', 'SPI/I2S': 'SPI3_MOSI_1, I2S3_SD_1', 'FSMC/SDIO': 'SDIO_CK, SDIO_CK_1', DVP: 'DVP_D9, DVP_D9_1' } },
  { pin: 'PC13', func: { 'TIM1/8': 'TIM8_CH4_1', SYS: 'TAMPER_RTC' } },
  { pin: 'PC14', func: { 'USART6/7/8/9/10': 'USART10_CTS, USART10_CTS_1', SYS: 'OSC32_IN' } },
  { pin: 'PC15', func: { 'USART6/7/8/9/10': 'USART10_RTS, USART10_RTS_1', SYS: 'OSC32_OUT' } },
  { pin: 'PD0', func: { SYS: 'OSC_IN', 'FSMC/SDIO': 'FSMC_D2, FSMC_D2_1', CAN: 'CAN_RX_3' } },
  { pin: 'PD1', func: { SYS: 'OSC_OUT', 'FSMC/SDIO': 'FSMC_D3, FSMC_D3_1', CAN: 'CAN_TX_3' } },
  { pin: 'PD2', func: { 'TIM2/3/4/5': 'TIM3_ETR, TIM3_ETR_1, TIM3_ETR_2', 'USART1/2/3/4/5': 'USART4_RTS, USART5_RX', 'FSMC/SDIO': 'SDIO_CMD, SDIO_CMD_1, FSMC_NADV, FSMC_NADV_1', DVP: 'DVP_D11, DVP_D11_1' } },
  { pin: 'PD3', func: { 'USART1/2/3/4/5': 'USART2_CTS_1', 'FSMC/SDIO': 'FSMC_CLK, FSMC_CLK_1' } },
  { pin: 'PD4', func: { 'USART1/2/3/4/5': 'USART2_RTS_1', 'FSMC/SDIO': 'FSMC_NOE, FSMC_NOE_1' } },
  { pin: 'PD5', func: { 'USART1/2/3/4/5': 'USART2_TX_1', 'FSMC/SDIO': 'FSMC_NWE, FSMC_NWE_1' } },
  { pin: 'PD6', func: { 'USART1/2/3/4/5': 'USART2_RX_1', 'FSMC/SDIO': 'FSMC_NWAIT, FSMC_NWAIT_1', DVP: 'DVP_D10' } },
  { pin: 'PD7', func: { 'USART1/2/3/4/5': 'USART2_CK_1', 'FSMC/SDIO': 'FSMC_NE1, FSMC_NE1_1, FSMC_NCE2, FSMC_NCE2_1' } },
  { pin: 'PD8', func: { 'USART1/2/3/4/5': 'USART3_TX_3', 'USART6/7/8/9/10': 'USART9_CK, USART9_CK_1', 'FSMC/SDIO': 'FSMC_D13, FSMC_D13_1', LTDC: 'LTDC_G5' } },
  { pin: 'PD9', func: { 'USART1/2/3/4/5': 'USART3_RX_3', 'FSMC/SDIO': 'FSMC_D14, FSMC_D14_1' } },
  { pin: 'PD10', func: { 'USART1/2/3/4/5': 'USART3_CK_2, USART3_CK_3', 'USART6/7/8/9/10': 'USART10_CK_2, USART10_CK_3', 'FSMC/SDIO': 'FSMC_D15, FSMC_D15_1' } },
  { pin: 'PD11', func: { 'USART1/2/3/4/5': 'USART3_CTS_2, USART3_CTS_3', 'USART6/7/8/9/10': 'USART10_TX_2, USART10_TX_3', 'FSMC/SDIO': 'FSMC_A16, FSMC_A16_1' } },
  { pin: 'PD12', func: { 'TIM2/3/4/5': 'TIM4_CH1_1', 'USART1/2/3/4/5': 'USART3_RTS_2, USART3_RTS_3', 'USART6/7/8/9/10': 'USART10_RX_2, USART10_RX_3', 'FSMC/SDIO': 'FSMC_A17, FSMC_A17_1' } },
  { pin: 'PD13', func: { 'TIM2/3/4/5': 'TIM4_CH2_1', 'USART6/7/8/9/10': 'USART10_CTS_2, USART10_CTS_3', 'FSMC/SDIO': 'FSMC_A18, FSMC_A18_1' } },
  { pin: 'PD14', func: { 'TIM2/3/4/5': 'TIM4_CH3_1', 'USART6/7/8/9/10': 'USART10_RTS_2, USART10_RTS_3', ETH: 'LED0_1', 'FSMC/SDIO': 'FSMC_D0, FSMC_D0_1' } },
  { pin: 'PD15', func: { 'TIM2/3/4/5': 'TIM4_CH4_1', ETH: 'LED1_1', 'FSMC/SDIO': 'FSMC_D1, FSMC_D1_1' } },
  { pin: 'PE0', func: { 'TIM2/3/4/5': 'TIM4_ETR, TIM4_ETR_1', 'USART1/2/3/4/5': 'USART4_TX_2, USART4_TX_3', 'USART6/7/8/9/10': 'USART6_CTS_1, USART10_TX', 'FSMC/SDIO': 'FSMC_NBL0, FSMC_NBL0_1', LTDC: 'LTDC_DE' } },
  { pin: 'PE1', func: { 'USART1/2/3/4/5': 'USART4_RX_2, USART4_RX_3', 'USART6/7/8/9/10': 'USART6_RTS_1, USART10_RX', 'FSMC/SDIO': 'FSMC_NBL1, FSMC_NBL1_1', LTDC: 'LTDC_CLK' } },
  { pin: 'PE2', func: { 'USART6/7/8/9/10': 'USART9_CK_2, USART9_CK_3', 'FSMC/SDIO': 'FSMC_A23, FSMC_A23_1' } },
  { pin: 'PE3', func: { 'USART6/7/8/9/10': 'USART9_TX_2, USART9_TX_3', 'FSMC/SDIO': 'FSMC_A19, FSMC_A19_1' } },
  { pin: 'PE4', func: { 'USART6/7/8/9/10': 'USART9_RX_2, USART9_RX_3', 'FSMC/SDIO': 'FSMC_A20, FSMC_A20_1' } },
  { pin: 'PE5', func: { 'USART6/7/8/9/10': 'USART9_CTS_2, USART9_CTS_3', 'FSMC/SDIO': 'FSMC_A21, FSMC_A21_1' } },
  { pin: 'PE6', func: { 'USART6/7/8/9/10': 'USART9_RTS_2, USART9_RTS_3', 'FSMC/SDIO': 'FSMC_A22, FSMC_A22_1' } },
  { pin: 'PE7', func: { 'TIM1/8': 'TIM1_ETR_3', 'FSMC/SDIO': 'FSMC_D4' } },
  { pin: 'PE8', func: { 'TIM1/8': 'TIM1_CH1N_3', 'USART1/2/3/4/5': 'USART5_TX_2, USART5_TX_3', 'USART6/7/8/9/10': 'USART9_CTS, USART9_CTS_1', ETH: 'LED0', 'FSMC/SDIO': 'FSMC_D5, FSMC_D5_1' } },
  { pin: 'PE9', func: { 'TIM1/8': 'TIM1_CH1_3', 'USART1/2/3/4/5': 'USART5_RX_2, USART5_RX_3', 'USART6/7/8/9/10': 'USART9_RTS, USART9_RTS_1', ETH: 'LED1', 'FSMC/SDIO': 'FSMC_D6, FSMC_D6_1' } },
  { pin: 'PE10', func: { 'TIM1/8': 'TIM1_CH2N_3', 'USART6/7/8/9/10': 'USART6_TX_2, USART8_CTS_1', 'FSMC/SDIO': 'FSMC_D7, FSMC_D7_1' } },
  { pin: 'PE11', func: { 'TIM1/8': 'TIM1_CH2_3', 'USART6/7/8/9/10': 'USART6_RX_2, USART8_RTS_1', 'FSMC/SDIO': 'FSMC_D8, FSMC_D8_1' } },
  { pin: 'PE12', func: { 'TIM1/8': 'TIM1_CH3N_3', 'USART1/2/3/4/5': 'USART4_CK_2, USART4_CK_3', 'USART6/7/8/9/10': 'USART10_CK, USART10_CK_1', SYS: 'BOOT0' } }
];

function parseCSV(text) {
  const rows = [];
  let row = [];
  let field = '';
  let quoted = false;

  for (let i = 0; i < text.length; i += 1) {
    const char = text[i];
    if (quoted) {
      if (char === '"' && text[i + 1] === '"') { field += '"'; i += 1; }
      else if (char === '"') quoted = false;
      else field += char;
    } else if (char === '"') quoted = true;
    else if (char === ',') { row.push(field.trim()); field = ''; }
    else if (char === '\n' || char === '\r') {
      if (char === '\r' && text[i + 1] === '\n') i += 1;
      row.push(field.trim()); field = '';
      if (row.some((cell) => cell !== '')) rows.push(row);
      row = [];
    } else field += char;
  }
  if (field.length || row.length) { row.push(field.trim()); if (row.some((cell) => cell !== '')) rows.push(row); }
  return rows;
}

function renderHeader() {
  head.innerHTML = '';
  columns.forEach((column, index) => {
    const th = document.createElement('th');
    th.scope = 'col';
    th.dataset.column = index;
    const button = document.createElement('button');
    button.type = 'button';
    button.innerHTML = `${column}<span class="sort-mark" aria-hidden="true">↕</span>`;
    button.addEventListener('click', () => {
      if (sortColumn === index) sortDirection *= -1;
      else { sortColumn = index; sortDirection = 1; }
      render();
    });
    th.append(button);
    head.append(th);
  });
}

function buildColumnPicker() {
  columnMenu.replaceChildren();
  const selectAllLabel = document.createElement('label');
  const selectAll = document.createElement('input');
  selectAll.type = 'checkbox';
  selectAll.checked = visibleColumns.size === columns.length;
  selectAllLabel.append(selectAll, document.createTextNode('Select all'));
  columnMenu.append(selectAllLabel);
  const defaultButton = document.createElement('button');
  defaultButton.type = 'button';
  defaultButton.className = 'menu-action';
  defaultButton.textContent = 'Default';
  defaultButton.addEventListener('click', () => {
    visibleColumns.clear();
    columns.forEach((_, index) => visibleColumns.add(index));
    columnMenu.querySelectorAll('input[data-column]').forEach((checkbox) => {
      checkbox.checked = visibleColumns.has(Number(checkbox.dataset.column));
    });
    updateSelectAll();
    applyColumnVisibility();
  });
  columnMenu.append(defaultButton);
  const divider = document.createElement('div');
  divider.className = 'menu-divider';
  columnMenu.append(divider);

  columns.forEach((column, index) => {
    if (index < 2) return;
    const label = document.createElement('label');
    const checkbox = document.createElement('input');
    checkbox.type = 'checkbox';
    checkbox.dataset.column = index;
    checkbox.checked = visibleColumns.has(index);
    label.append(checkbox, document.createTextNode(column));
    columnMenu.append(label);
  });

  selectAll.addEventListener('change', () => {
    visibleColumns.clear();
    if (selectAll.checked) columns.forEach((_, index) => visibleColumns.add(index));
    else {
      visibleColumns.add(0);
      visibleColumns.add(1);
    }
    columnMenu.querySelectorAll('input[data-column]').forEach((checkbox) => {
      checkbox.checked = visibleColumns.has(Number(checkbox.dataset.column));
    });
    updateSelectAll();
    applyColumnVisibility();
  });

  columnMenu.querySelectorAll('input[data-column]').forEach((checkbox) => {
    checkbox.addEventListener('change', () => {
      const index = Number(checkbox.dataset.column);
      if (checkbox.checked) visibleColumns.add(index);
      else visibleColumns.delete(index);
      updateSelectAll();
      applyColumnVisibility();
    });
  });

  function updateSelectAll() {
    const allSelected = columns.slice(2).every((_, offset) => visibleColumns.has(offset + 2));
    const noneSelected = columns.slice(2).every((_, offset) => !visibleColumns.has(offset + 2));
    selectAll.checked = allSelected;
    selectAll.indeterminate = !allSelected && !noneSelected;
  }
}

function applyColumnVisibility() {
  const widths = activeDataset === 'Price'
    ? [38, 90, 102, 102, 100, 70, 78, 90, 60, 90]
    : activeDataset !== 'Block' && activeDataset !== 'Diagram'
      ? [...columnWidths, 100]
    : columnWidths;
  const visibleWidth = columns.reduce((total, _, index) => total + (visibleColumns.has(index) ? widths[index] : 0), 0);
  table.style.width = `${visibleWidth}px`;
  document.querySelectorAll('thead th').forEach((cell, index) => {
    cell.hidden = !visibleColumns.has(index);
    cell.style.width = `${widths[index]}px`;
  });
  body.querySelectorAll('tr').forEach((row) => {
    row.querySelectorAll('td').forEach((cell, index) => {
      cell.hidden = !visibleColumns.has(index);
    });
  });
}

function render() {
  const query = search.value.trim().toLowerCase();
  const selectedPackage = packageFilter.value;
  const filtered = chips.filter((chip) => {
    const matchesText = chip.some((value) => value.toLowerCase().includes(query));
    const matchesPackage = !selectedPackage || chip[16] === selectedPackage;
    return matchesText && matchesPackage;
  });

  if (sortColumn !== null) filtered.sort((a, b) => {
    const left = a[sortColumn] || '';
    const right = b[sortColumn] || '';
    const priceSort = activeDataset === 'Price' && sortColumn === 2;
    const packageSort = columns[sortColumn] === 'Package';
    const leftNumber = priceSort
      ? Number.parseFloat(left.match(/\d+(?:\.\d+)?/)?.[0])
      : Number.parseFloat(left.replace(/[^\d.]/g, ''));
    const rightNumber = priceSort
      ? Number.parseFloat(right.match(/\d+(?:\.\d+)?/)?.[0])
      : Number.parseFloat(right.replace(/[^\d.]/g, ''));
    const comparison = packageSort || Number.isNaN(leftNumber) || Number.isNaN(rightNumber)
      ? left.localeCompare(right, undefined, { numeric: true, sensitivity: 'base' })
      : leftNumber - rightNumber;
    return comparison * sortDirection;
  });

  body.replaceChildren();
  if (!filtered.length) {
    const row = document.createElement('tr');
    const cell = document.createElement('td');
    cell.className = 'message';
    cell.colSpan = columns.length;
    cell.textContent = 'No chips match that search.';
    row.append(cell);
    body.append(row);
  } else {
    const fragment = document.createDocumentFragment();
    filtered.forEach((chip, rowIndex) => {
      const row = document.createElement('tr');
      chip.forEach((value, index) => {
        const cell = document.createElement('td');
        const linkColumn = (activeDataset === 'Price' && columns[index] === 'LCSC') || columns[index] === 'Datasheet';
        if (linkColumn && value.trim()) {
          try {
            const url = new URL(value.trim());
            if (url.protocol === 'http:' || url.protocol === 'https:') {
              const link = document.createElement('a');
              link.href = url.href;
              link.textContent = 'link';
              cell.append(link);
            } else cell.textContent = value;
          } catch {
            cell.textContent = value;
          }
        } else cell.textContent = index === 0 ? String(rowIndex + 1) : value;
        if (index === 0) cell.className = 'chip-id';
        if (columns[index] === 'Part No.' && value.includes('*')) cell.classList.add('part-no-asterisk');
        row.append(cell);
      });
      fragment.append(row);
    });
    body.append(fragment);
  }

  resultCount.textContent = `${filtered.length} of ${chips.length} chips`;
  head.querySelectorAll('th').forEach((th, index) => {
    const active = index === sortColumn;
    th.setAttribute('aria-sort', active ? (sortDirection === 1 ? 'ascending' : 'descending') : 'none');
    th.querySelector('.sort-mark').textContent = active ? (sortDirection === 1 ? '↑' : '↓') : '↕';
  });
  applyColumnVisibility();
}

function showError(message) {
  resultCount.textContent = 'Could not load chip data';
  body.innerHTML = '';
  const row = document.createElement('tr');
  const cell = document.createElement('td');
  cell.className = 'message';
  cell.colSpan = columns.length;
  cell.textContent = message;
  row.append(cell);
  body.append(row);
}

async function loadChips(datasetName = activeDataset) {
  try {
    const isPrice = datasetName === 'Price';
    columns = isPrice
      ? ['#', 'Part No.', 'Price', 'Price 2', 'Freq', 'SRAM', 'Flash', 'Package', 'LCSC', 'Datasheet']
      : ['#', 'Part No.', 'Freq', 'SRAM', 'Flash', 'VMIN', 'VMAX', 'GPIO', 'SPI', 'IIC', 'UART', 'RTC', 'IIS', 'CAN', 'USB2.0', 'Features', 'Package', 'Datasheet'];
    visibleColumns.clear();
    columns.forEach((_, index) => visibleColumns.add(index));
    packageFilter.closest('.filter-wrap').hidden = isPrice;
    columnPicker.hidden = isPrice;
    document.querySelector('.catalog').classList.toggle('price-view', isPrice);
    document.querySelector('.catalog').setAttribute('aria-label', isPrice ? 'Chip prices' : 'CH32 chip table');
    const dataSelectors = Array.isArray(datasets[datasetName]) ? datasets[datasetName] : [datasets[datasetName]];
    const records = dataSelectors.flatMap((selector) => {
      const csvText = document.querySelector(selector)?.textContent;
      if (!csvText?.trim()) throw new Error(`Embedded ${datasetName} data is missing.`);
      const datasetRecords = parseCSV(csvText);
      const header = datasetRecords.shift();
      const expectedHeaderColumns = columns.length;
      if (!header || header.length !== expectedHeaderColumns) throw new Error(`The ${datasetName} data should contain ${expectedHeaderColumns} columns.`);
      return datasetRecords;
    });
    const expectedRecordColumns = columns.length - 1;
    chips = records
      .map((record) => record[0] === '' ? record.slice(1) : record)
      .filter((record) => isPrice ? record.length <= expectedRecordColumns : record.length === expectedRecordColumns)
      .map((record) => ['', ...record, ...Array(Math.max(0, columns.length - 1 - record.length)).fill('')]);
    if (!chips.length) throw new Error(`The ${datasetName} CSV does not contain any chip rows.`);

    packageFilter.replaceChildren(new Option('All packages', ''));
    [...new Set(chips.map((chip) => chip[16]).filter(Boolean))].sort().forEach((item) => {
      const option = document.createElement('option');
      option.value = item;
      option.textContent = item.replaceAll('_', ' ');
      packageFilter.append(option);
    });
    renderHeader();
    buildColumnPicker();
    render();
  } catch (error) {
    showError(`${error.message} Run a local web server or open the bundled HTML file.`);
  }
}

function readBlockData() {
  const text = document.querySelector('#embedded-block-data')?.textContent || '';
  return text.split(/\r?\n/).map((line) => line.trim()).filter(Boolean).map((line) => {
    const segments = line.split(';').map((segment) => segment.trim());
    const headerParts = (segments.shift() || '').split(',').map((item) => item.trim()).filter(Boolean);
    const sections = segments.filter(Boolean).map((segment) => {
      const isRow = segment.startsWith('#r:');
      const content = isRow ? segment.slice(3).trim() : segment;
      return {
        type: isRow ? 'row' : 'column',
        items: isRow
          ? (content ? [content] : [])
          : content.split(',').map((item) => item.trim()).filter(Boolean)
      };
    });
    return { name: headerParts[0], headerParts, sections };
  }).filter((chip) => chip.name && chip.sections.length);
}

const blockChips = readBlockData();

const pinColorCodes = {
  analog: '#e9c46a',
  timer: '#5db7b0',
  spi: '#c084fc',
  i2c: '#7b9cff',
  uart: '#f4a261',
  aurt: '#f4a261',
  other: '#aeb4b9',
  vdd: '#fa1717',
  vss: '#8a5b3d'
};

function resolvePinColor(color) {
  if (!color) return '';
  return color.startsWith('#') ? color : (pinColorCodes[color.toLowerCase()] || pinColorCodes.other);
}

function pinLabelTextColor(backgroundColor, fallback) {
  const resolvedColor = resolvePinColor(backgroundColor);
  if (!resolvedColor) return fallback;
  let hex = resolvedColor.slice(1);
  if (hex.length === 3 || hex.length === 4) hex = [...hex.slice(0, 3)].map((part) => part + part).join('');
  if (hex.length < 6) return fallback;
  const red = parseInt(hex.slice(0, 2), 16);
  const green = parseInt(hex.slice(2, 4), 16);
  const blue = parseInt(hex.slice(4, 6), 16);
  return (red * 299 + green * 587 + blue * 114) / 1000 < 145 ? '#fff' : '#101719';
}

function readPinoutData() {
  const data = document.getElementById('embedded-pinout-data');
  if (!data) return [];
  return JSON.parse(data.textContent).map((part) => ({
    id: `${part.partNumber}:${part.packageId}`,
    name: part.family,
    partNumber: part.partNumber,
    packageName: part.packageId,
    pins: part.pins.map((pin) => ({
      ...pin,
      numberColor: pin.numberColor || '',
      labels: pin.labels.map((label) => ({ text: label.text, color: label.color || '' }))
    }))
  })).filter((part) => part.name && part.pins.length);
}

const pinoutChips = readPinoutData();
const chipPartOrder = [
  'CH32V002/4', 'CH32V003', 'CH32V005/6', 'CH32x007', 'CH32x103',
  'CH32V203', 'CH32V208', 'CH32x4xx', 'CH570/2', 'CH582/3', 'CH584/5', 'CH591/2'
];
const chipPartOptions = [...new Set(pinoutChips.map((chip) => chip.name))]
  .sort((a, b) => chipPartOrder.indexOf(a) - chipPartOrder.indexOf(b))
  .map((name) => new Option(name, name));
const packageTemplates = [
  ['SOP-16', 16],
  ['TSSOP-16', 16],
  ['TSSOP-20', 20],
  ['QSOP-24', 24],
  ['QSOP-28', 28],
  ['DFN-10X3', 10],
  ['QFN-12', 12],
  ['QFN-20', 20],
  ['QFN-28', 28],
  ['QFN-32', 32],
  ['QFN-48', 48],
  ['QFN-48x7', 48],
  ['QFN-68', 68],
  ['LQFP-48', 48],
  ['LQFP-64', 64],
  ['LQFP-64M', 64]
];
activeChipPart = chipPartOptions[0]?.value || '';
chipPartTabs.replaceChildren(...chipPartOptions.map((option) => {
  const button = document.createElement('button');
  button.type = 'button';
  button.role = 'tab';
  button.dataset.part = option.value;
  button.textContent = option.textContent;
  button.classList.toggle('active', option.value === activeChipPart);
  button.setAttribute('aria-selected', String(option.value === activeChipPart));
  return button;
}));
packageSelect.add(new Option('All packages', ''));
const packageNames = new Set([
  ...packageTemplates.map(([name]) => name),
  ...pinoutChips.map((part) => part.packageName)
]);
packageNames.forEach((name) => packageSelect.add(new Option(name, name)));

function makePinElement(pin, side) {
  const row = document.createElement('div');
  row.className = `pinout-pin-${side}`;
  row.style.cssText = 'display:grid;min-width:0;align-items:center;gap:6px';
  const number = document.createElement('span');
  number.style.cssText = 'position:relative;display:flex;width:24px;height:18px;align-items:center;justify-content:center;gap:3px;border:1px solid #53675a;border-radius:0;background:#23312e;color:#c7d0ca;font:500 10px var(--mono)';
  number.textContent = pin.number;
  if (pin.numberColor) number.style.color = resolvePinColor(pin.numberColor);
  if (pin.number === 1) {
    const marker = document.createElement('span');
    marker.className = 'pinout-pin1-marker';
    marker.setAttribute('aria-label', 'Pin 1 indicator');
    number.append(marker);
  }
  const labels = document.createElement('span');
  labels.style.cssText = 'display:grid;min-width:0;gap:1px';
  pin.labels.forEach((label, index) => {
    const text = document.createElement('span');
    text.style.cssText = index === 0
      ? 'overflow-wrap:anywhere;color:#c7d0ca;font:500 10px var(--mono)'
      : 'overflow-wrap:anywhere;color:#c7d0ca;font:9px var(--mono)';
    text.textContent = label.text;
    if (label.color) text.style.color = resolvePinColor(label.color);
    labels.append(text);
  });
  if (side === 'left') row.append(labels, number);
  else if (side === 'right') row.append(number, labels);
  else if (side === 'top') row.append(labels, number);
  else row.append(number, labels);
  return row;
}

function makeInteriorPinCell(pin, showNumber) {
  const cell = document.createElement('span');
  cell.style.cssText = 'min-width:0;padding:2px;overflow-wrap:anywhere';
  if (!pin) return cell;
  if (showNumber) {
    cell.style.cssText = 'position:relative;display:flex;align-items:center;justify-content:center;gap:3px;color:#c7d0ca;font:500 12px var(--mono);text-align:center';
    const number = document.createElement('span');
    number.textContent = pin.number;
    cell.append(number);
    if (pin.number === 1) {
      const marker = document.createElement('span');
      marker.className = 'pinout-pin1-marker';
      marker.setAttribute('aria-label', 'Pin 1 indicator');
      cell.append(marker);
    }
    if (pin.numberColor) cell.style.color = resolvePinColor(pin.numberColor);
    return cell;
  }
  cell.style.cssText = 'color:#c7d0ca;font:500 10px var(--mono);text-align:center';
  const label = pin.labels[0];
  if (label) {
    cell.textContent = label.text;
    if (label.color) cell.style.color = resolvePinColor(label.color);
  }
  return cell;
}

function formatPinoutPartNumber(chip) {
  return chip.partNumber?.replace(/^(CH32[FLMV]\d{3})(?=[A-Z0-9])/, '$1-') || chip.name;
}

function makeAlternatePinLabels(pin, side) {
  const row = document.createElement('div');
  row.className = `pinout-alt-row pinout-alt-row-${side}`;
  const wire = document.createElement('div');
  wire.setAttribute('aria-hidden', 'true');
  wire.style.cssText = 'position:absolute;top:calc(50% - .5px);right:0;left:0;z-index:0;height:0;border-top:1px solid var(--pin-wire)';
  row.append(wire);
  const [primary, ...labels] = pin.labels;
  const primaryParts = primary?.text.split('/') || [];
  const pinName = primaryParts.shift();
  const functions = [
    ...primaryParts.map((text) => ({ text, color: primary.color })),
    ...labels.flatMap((label) => label.text.split('/').map((text) => ({ text, color: label.color })))
  ];
  if (primary) {
    const text = document.createElement('span');
    text.className = 'pinout-pin-name-block';
    text.textContent = pinName;
    text.style.backgroundColor = resolvePinColor(primary.color) || pinColorCodes.other;
    text.style.color = pinLabelTextColor(primary.color, '#101719');
    row.append(text);
  }
  functions.forEach((label) => {
    const text = document.createElement('span');
    text.className = 'pinout-function-block';
    text.textContent = label.text;
    const backgroundColor = resolvePinColor(label.color) || pinColorCodes.other;
    text.style.backgroundColor = backgroundColor;
    text.style.color = pinLabelTextColor(label.color, '#101719');
    row.append(text);
  });
  return row;
}

const generatedRows = (first, count, step) => Array.from({ length: count }, (_, index) => first + index * step);
const qfnLayouts = {
  3: {
    baseViewHeight: 445, titleY: 55, centerY: 265, bodySide: 180, innerBodySide: 146, pinOneDotOffset: 19, markerSize: 20, qfnClass: '',
    groups: [
      { nums: [1, 2, 3], ys: [115, 155, 195] },
      { nums: [4, 5, 6], ys: [335, 375, 415] },
      { nums: [12, 11, 10], ys: [115, 155, 195] },
      { nums: [9, 8, 7], ys: [335, 375, 415] }
    ]
  },
  5: {
    baseViewHeight: 445, titleY: 15, centerY: 265, bodySide: 180, innerBodySide: 146, pinOneDotOffset: 19, markerSize: 20, qfnClass: '',
    groups: [
      { nums: [1, 2, 3, 4, 5], ys: [70, 106, 142, 178, 214] },
      { nums: [6, 7, 8, 9, 10], ys: [316, 352, 388, 424, 460] },
      { nums: [20, 19, 18, 17, 16], ys: [70, 106, 142, 178, 214] },
      { nums: [15, 14, 13, 12, 11], ys: [316, 352, 388, 424, 460] }
    ]
  },
  7: {
    baseViewHeight: 510, titleY: -20, centerY: 300, bodySide: 180, innerBodySide: 146, pinOneDotOffset: 13, markerSize: 16.5,
    qfnClass: ' pinout-qfn-28 pinout-qfn-large',
    groups: [
      { nums: [1, 2, 3, 4, 5, 6, 7], ys: generatedRows(12, 7, 38) },
      { nums: [8, 9, 10, 11, 12, 13, 14], ys: generatedRows(360, 7, 38) },
      { nums: [28, 27, 26, 25, 24, 23, 22], ys: generatedRows(12, 7, 38) },
      { nums: [21, 20, 19, 18, 17, 16, 15], ys: generatedRows(360, 7, 38) }
    ]
  },
  8: {
    baseViewHeight: 510, titleY: -80, centerY: 300, bodySide: 180, innerBodySide: 146, pinOneDotOffset: 13, markerSize: 16.5,
    qfnClass: ' pinout-qfn-32 pinout-qfn-large',
    groups: [
      { nums: [1, 2, 3, 4, 5, 6, 7, 8], ys: generatedRows(-18, 8, 38) },
      { nums: [9, 10, 11, 12, 13, 14, 15, 16], ys: generatedRows(352, 8, 38) },
      { nums: [32, 31, 30, 29, 28, 27, 26, 25], ys: generatedRows(-18, 8, 38) },
      { nums: [24, 23, 22, 21, 20, 19, 18, 17], ys: generatedRows(352, 8, 38) }
    ]
  },
  12: {
    baseViewHeight: 1000, titleY: 120, centerY: 600, bodySide: 266, innerBodySide: 216, pinOneDotOffset: 13, markerSize: 18,
    qfnClass: ' pinout-qfn-48',
    groups: [
      { nums: [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12], ys: generatedRows(191, 12, 34) },
      { nums: [13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24], ys: generatedRows(635, 12, 34) },
      { nums: [48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37], ys: generatedRows(191, 12, 34) },
      { nums: [36, 35, 34, 33, 32, 31, 30, 29, 28, 27, 26, 25], ys: generatedRows(635, 12, 34) }
    ]
  },
  16: {
    baseViewHeight: 1200, titleY: 60, centerY: 700, bodySide: 440, innerBodySide: 352, pinOneDotOffset: 13, markerSize: 20,
    qfnClass: ' pinout-lqfp64',
    groups: [
      { nums: generatedRows(1, 16, 1), ys: generatedRows(131, 16, 34) },
      { nums: generatedRows(17, 16, 1), ys: generatedRows(759, 16, 34) },
      { nums: generatedRows(64, 16, -1), ys: generatedRows(131, 16, 34) },
      { nums: generatedRows(48, 16, -1), ys: generatedRows(759, 16, 34) }
    ]
  },
  17: {
    baseViewHeight: 1178, titleY: 35, centerY: 650, bodySide: 470, innerBodySide: 376, pinOneDotOffset: 19, markerSize: 16.5,
    qfnClass: ' pinout-qfn-68',
    groups: [
      { nums: generatedRows(1, 17, 1), ys: generatedRows(78, 17, 33) },
      { nums: generatedRows(18, 17, 1), ys: generatedRows(694, 17, 33) },
      { nums: generatedRows(68, 17, -1), ys: generatedRows(78, 17, 33) },
      { nums: generatedRows(51, 17, -1), ys: generatedRows(694, 17, 33) }
    ]
  }
};

function makeQfnReferenceDiagram(chip) {
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  const setAttrs = (element, attrs) => Object.entries(attrs).forEach(([key, value]) => element.setAttribute(key, value));
  const add = (parent, tag, attrs = {}, text = '') => {
    const element = document.createElementNS('http://www.w3.org/2000/svg', tag);
    setAttrs(element, attrs);
    if (text) element.textContent = text;
    parent.append(element);
    return element;
  };
  const pinCount = Math.max(...chip.pins.map((pin) => pin.number));
  const perSide = pinCount / 4;
  const layout = qfnLayouts[perSide] || qfnLayouts[5];
  const baseViewHeight = layout.baseViewHeight;
  const titleY = layout.titleY;
  const viewTop = titleY - 30;
  const viewHeight = baseViewHeight - (viewTop - 25);
  setAttrs(svg, { class: `pinout-qfn-reference${layout.qfnClass}`, viewBox: `140 ${viewTop} 1120 ${viewHeight}`, role: 'img', 'aria-label': `${formatPinoutPartNumber(chip)} ${chip.packageName} pinout` });
  add(svg, 'text', { x: 700, y: titleY, class: 'qfn-title' }, formatPinoutPartNumber(chip));

  const cx = 700;
  const cy = layout.centerY;
  const bodySide = layout.bodySide;
  const innerBodySide = layout.innerBodySide;
  const radius = bodySide / Math.SQRT2;
  add(svg, 'rect', { x: cx - bodySide / 2, y: cy - bodySide / 2, width: bodySide, height: bodySide, transform: `rotate(45 ${cx} ${cy})`, fill: '#777b7c', stroke: '#101718', 'stroke-width': 3 });
  add(svg, 'rect', { x: cx - innerBodySide / 2, y: cy - innerBodySide / 2, width: innerBodySide, height: innerBodySide, transform: `rotate(45 ${cx} ${cy})`, fill: '#c9cccb', stroke: '#101718', 'stroke-width': 2 });
  add(svg, 'text', { x: cx, y: cy - 12, class: 'qfn-center-title' }, chip.packageName);
  add(svg, 'text', { x: cx, y: cy + 18, class: 'qfn-center-title' }, 'TOP VIEW');

  const pinMap = new Map(chip.pins.map((pin) => [pin.number, pin]));
  if (pinMap.has(0)) {
    const pinZeroName = pinMap.get(0).labels.map((label) => label.text).filter(Boolean).join('/') || 'VSS';
    add(svg, 'text', { x: cx, y: cy + 55, class: 'qfn-badge-text', fill: '#101719' }, `0 · ${pinZeroName}`);
  }
  const edgePin = (start, end, index, sideCount) => {
    const t = (index + 1) / (sideCount + 1);
    return { x: start.x + (end.x - start.x) * t, y: start.y + (end.y - start.y) * t };
  };
  const corners = {
    top: { x: cx, y: cy - radius },
    right: { x: cx + radius, y: cy },
    bottom: { x: cx, y: cy + radius },
    left: { x: cx - radius, y: cy }
  };
  const groupGeometry = [
    { start: corners.top, end: corners.left, side: 'left', vertex: 'top' },
    { start: corners.left, end: corners.bottom, side: 'left', vertex: 'bottom' },
    { start: corners.top, end: corners.right, side: 'right', vertex: 'top' },
    { start: corners.right, end: corners.bottom, side: 'right', vertex: 'bottom' }
  ];
  const groupSpecs = layout.groups;
  const groups = groupSpecs.map((spec, index) => ({ ...groupGeometry[index], ...spec }));
  const pinPoints = new Map();
  groups.forEach((group) => group.nums.forEach((number, index) => pinPoints.set(number, edgePin(group.start, group.end, index, group.nums.length))));
  const lastPinY = Math.max(...groups.flatMap((group) => group.ys));
  setAttrs(svg, { viewBox: `140 ${viewTop} 1120 ${lastPinY + 32 - viewTop}` });
  const pinOnePoint = pinPoints.get(1);
  const pinOneDotOffset = layout.pinOneDotOffset;
  if (pinOnePoint) add(svg, 'circle', { cx: pinOnePoint.x + pinOneDotOffset, cy: pinOnePoint.y + pinOneDotOffset, r: 4, fill: '#111718' });

  groups.forEach((group) => group.nums.forEach((number, index) => {
    const pin = pinMap.get(number);
    if (!pin) return;
    const point = pinPoints.get(number);
    const y = group.ys[index];
    const markerSize = layout.markerSize;
    const markerEdge = markerSize / Math.SQRT2;
    const wireDirection = group.vertex === 'top' ? -1 : 1;
    const markerVertexY = point.y + wireDirection * markerEdge;
    const pinNameGap = 44;
    const nameEdge = point.x + (group.side === 'left' ? -pinNameGap : pinNameGap);
    const labels = pin.labels.flatMap((label) => label.text.split('/').filter(Boolean).map((text) => ({ text, color: label.color })));
    const pinName = labels.shift() || { text: '', color: '' };
    const functions = labels;
    const labelScale = perSide === 17 ? 0.82 : perSide === 7 || perSide === 8 ? 0.826 : 1;
    const labelGap = 15 * labelScale;
    const mainWidth = Math.max(44, pinName.text.length * 6.8 + 10) * labelScale;
    const blocks = functions.map((label) => ({ label, width: Math.max(34, label.text.length * 6.8 + 16) * labelScale }));
    const mainX = group.side === 'left' ? nameEdge - mainWidth : nameEdge;
    const textX = nameEdge;
    add(svg, 'polyline', {
      points: `${point.x},${markerVertexY} ${point.x},${y} ${textX},${y}`,
      class: 'qfn-connector',
      stroke: resolvePinColor(pinName.color) || pinColorCodes.other
    });

    if (blocks.length) {
      const alternateWidth = blocks.reduce((total, block) => total + block.width, 0);
      const lineStart = group.side === 'left' ? mainX - alternateWidth - labelGap * blocks.length : mainX;
      const lineEnd = group.side === 'left' ? mainX + mainWidth : mainX + mainWidth + alternateWidth + labelGap * blocks.length;
      add(svg, 'line', { x1: lineStart, y1: y, x2: lineEnd, y2: y, class: 'qfn-label-connector' });
    }

    let cursor = mainX;
    const badge = (label, x, width, isPinName) => {
      const fill = resolvePinColor(label.color) || pinColorCodes.other;
      const badgeHeight = perSide === 17 ? 22.3 : perSide === 7 || perSide === 8 ? 22.3 : perSide === 12 || perSide === 16 ? 24 : 27;
      add(svg, 'rect', { x, y: y - badgeHeight / 2, width, height: badgeHeight, rx: 0, class: isPinName ? 'qfn-pin-name' : 'qfn-function', fill });
      add(svg, 'text', { x: x + width / 2, y: y + 1, class: isPinName ? 'qfn-badge-text qfn-pin-name-text' : 'qfn-badge-text', fill: pinLabelTextColor(label.color, '#101719') }, label.text);
    };
    if (group.side === 'left') {
      let x = mainX;
      badge(pinName, x, mainWidth, true, -1);
      blocks.forEach(({ label, width }) => {
        const nextX = x - labelGap - width;
        x = nextX;
        badge(label, x, width, false);
      });
    } else {
      badge(pinName, cursor, mainWidth, true, -1);
      cursor += mainWidth + labelGap;
      blocks.forEach(({ label, width }) => {
        badge(label, cursor, width, false);
        cursor += width + labelGap;
      });
    }

    const marker = add(svg, 'rect', { x: point.x - markerSize / 2, y: point.y - markerSize / 2, width: markerSize, height: markerSize, transform: `rotate(45 ${point.x} ${point.y})`, fill: '#c9cccb', stroke: '#14191a', 'stroke-width': 1.5 });
    if (pin.number === 1) marker.setAttribute('stroke', '#777');
    add(svg, 'text', { x: point.x, y: point.y + 1, class: 'qfn-pin-number' }, String(number));
  }));

  return svg;
}

function renderPinoutDiagram() {
  pinoutDiagram.replaceChildren();
  const selectedFamily = activeChipPart;
  const selectedPackage = packageSelect.value;
  let chips = pinoutChips.filter((item) => selectedPackage
    ? item.packageName === selectedPackage
    : item.name === selectedFamily);
  if (selectedPackage && !chips.length) {
    const template = packageTemplates.find(([name]) => name === selectedPackage);
    if (template) {
      chips = [{
        name: `${template[0]} template`,
        partNumber: `${template[0]} template`,
        packageName: template[0],
        pins: Array.from({ length: template[1] }, (_, index) => ({
          number: index + 1,
          numberColor: '',
          labels: [{ text: `P_${index + 1}`, color: '' }]
        }))
      }];
    }
  }
  if (!chips.length) {
    const message = document.createElement('p');
    message.style.cssText = 'margin:0;color:var(--muted)';
    message.textContent = 'Choose a chip part or package to view pinouts.';
    pinoutDiagram.append(message);
    return;
  }
  const packageSet = document.createElement('div');
  packageSet.className = 'pinout-package-set';
  chips.forEach((chip) => {
  if (/^LQFP-64M?$/.test(chip.packageName)) {
    packageSet.append(makeQfnReferenceDiagram(chip));
    return;
  }
  if (/^(QFN-(12|20|28|32|48|68)|QFN-48x7|LQFP-48)$/.test(chip.packageName)) {
    packageSet.append(makeQfnReferenceDiagram(chip));
    return;
  }
  const maxPin = Math.max(...chip.pins.map((pin) => pin.number));
  const stage = document.createElement('div');
  const body = document.createElement('div');
  body.className = 'pinout-chip-body';
  const chipName = document.createElement('strong');
  chipName.textContent = formatPinoutPartNumber(chip);
  const packageName = document.createElement('span');
  packageName.className = 'pinout-package-name';
  packageName.textContent = chip.packageName;
  body.append(chipName, packageName);

  const usesFourSides = /^(QFN|LQFP)-/.test(chip.packageName);
  if (usesFourSides) {
    const perSide = maxPin / 4;
    const topPins = chip.pins.filter((pin) => pin.number > perSide * 3 && pin.number <= perSide * 4).sort((a, b) => b.number - a.number);
    const rightPins = chip.pins.filter((pin) => pin.number > perSide * 2 && pin.number <= perSide * 3).sort((a, b) => b.number - a.number);
    const bottomPins = chip.pins.filter((pin) => pin.number > perSide && pin.number <= perSide * 2).sort((a, b) => a.number - b.number);
    const leftPins = chip.pins.filter((pin) => pin.number > 0 && pin.number <= perSide).sort((a, b) => a.number - b.number);
    const centerPad = chip.pins.find((pin) => pin.number === 0);
    if (centerPad) {
      const pad = document.createElement('span');
      pad.style.cssText = 'position:absolute;bottom:6px;left:50%;z-index:2;padding:2px 5px;transform:translateX(-50%);border:1px solid #53675a;background:#23312e;color:#c7d0ca;font:7px var(--mono)';
      pad.textContent = `0 · ${centerPad.labels[0]?.text || 'VSS'}`;
      body.append(pad);
    }
    stage.className = 'pinout-stage pinout-qfn-stage';
    stage.style.setProperty('--side-pins', perSide);
    const top = document.createElement('div');
    top.className = 'pinout-side pinout-side-top';
    topPins.forEach((pin) => top.append(makePinElement(pin, 'top')));
    const left = document.createElement('div');
    left.className = 'pinout-side pinout-side-left';
    leftPins.forEach((pin) => left.append(makePinElement(pin, 'left')));
    const right = document.createElement('div');
    right.className = 'pinout-side pinout-side-right';
    rightPins.forEach((pin) => right.append(makePinElement(pin, 'right')));
    const bottom = document.createElement('div');
    bottom.className = 'pinout-side pinout-side-bottom';
    bottomPins.forEach((pin) => bottom.append(makePinElement(pin, 'bottom')));
    stage.append(top, left, body, right, bottom);
  } else {
    const midpoint = Math.ceil(maxPin / 2);
    const leftPins = chip.pins.filter((pin) => pin.number <= midpoint).sort((a, b) => a.number - b.number);
    const rightPins = chip.pins.filter((pin) => pin.number > midpoint).sort((a, b) => b.number - a.number);
    stage.className = 'pinout-stage';
    stage.style.setProperty('--pin-rows', Math.max(leftPins.length, rightPins.length));
    const left = document.createElement('div');
    left.className = 'pinout-side pinout-side-left';
    const right = document.createElement('div');
    right.className = 'pinout-side pinout-side-right';
    const pinRows = Math.max(leftPins.length, rightPins.length);
    stage.style.setProperty('--pin-row-height', '30px');
    body.style.setProperty('--pin-rows', pinRows);
    const heading = document.createElement('div');
    heading.style.cssText = 'position:absolute;top:-30px;left:50%;z-index:2;display:grid;gap:2px;width:max-content;max-width:168px;transform:translateX(-50%);text-align:center';
    heading.append(chipName.cloneNode(true));
    body.replaceChildren();
    const centerPackageName = packageName.cloneNode(true);
    body.append(centerPackageName);
    for (let index = 0; index < pinRows; index += 1) {
      const leftPin = leftPins[index];
      const rightPin = rightPins[index];
      left.append(leftPin ? makeAlternatePinLabels(leftPin, 'left') : document.createElement('div'));
      right.append(rightPin ? makeAlternatePinLabels(rightPin, 'right') : document.createElement('div'));

      const interiorRow = document.createElement('div');
      interiorRow.style.cssText = 'display:grid;grid-template-columns:24px minmax(0,1fr) 77px minmax(0,1fr) 24px;align-items:center';
      interiorRow.append(
        makeInteriorPinCell(leftPin, true),
        document.createElement('span'),
        document.createElement('span'),
        document.createElement('span'),
        makeInteriorPinCell(rightPin, true)
      );
      body.append(interiorRow);
    }
    body.classList.add('pinout-two-side-body');
    const center = document.createElement('div');
    center.style.cssText = 'position:relative;min-width:0';
    center.append(heading, body);
    stage.append(left, center, right);
  }
  stage.classList.add(`pinout-package-${chip.packageName.toLowerCase().replace(/[^a-z0-9]+/g, '-')}`);
  packageSet.append(stage);
  });
  pinoutDiagram.append(packageSet);
}

function renderBlockDiagram() {
  blockDiagram.replaceChildren();
  if (!blockChips.length) {
    const message = document.createElement('p');
    message.style.cssText = 'margin:0;padding:48px 20px;border:1px dashed #40584d;border-radius:12px;color:var(--muted);text-align:center';
    message.textContent = 'No block diagram data is available yet.';
    blockDiagram.append(message);
    return;
  }

  blockChips.forEach((chip) => {
    const block = document.createElement('article');
    block.style.cssText = 'width:100%;min-width:0;overflow:hidden;border:1px solid #40584d;border-radius:16px;background:#172524;box-shadow:0 18px 44px #0004';
    const header = document.createElement('h2');
    header.style.cssText = "display:grid;align-items:center;margin:0;padding:7px 12px;border-bottom:1px solid var(--accent);background:#263628;color:var(--accent);font:400 12px 'Space Grotesk',sans-serif;text-align:center";
    header.style.gridTemplateColumns = `repeat(${chip.headerParts.length}, minmax(0, 1fr))`;
    chip.headerParts.forEach((item) => {
      const cell = document.createElement('span');
      cell.textContent = item;
      header.append(cell);
    });
    block.append(header);

    let columnRun = [];
    let columnIndex = 0;
    const flushColumns = () => {
      if (!columnRun.length) return;
      const columns = document.createElement('div');
      columns.style.display = 'grid';
      columns.style.gridTemplateColumns = `repeat(${columnRun.length}, minmax(110px, 1fr))`;
      columnRun.forEach((items) => {
        columnIndex += 1;
        const column = document.createElement('section');
        column.className = `block-group block-group-${columnIndex}`;
        column.style.cssText = 'min-width:0;margin:10px 5px;padding:12px 14px';
        const list = document.createElement('ul');
        items.forEach((item) => {
          const entry = document.createElement('li');
          entry.textContent = item;
          list.append(entry);
        });
        column.append(list);
        columns.append(column);
      });
      block.append(columns);
      columnRun = [];
    };

    chip.sections.forEach((section) => {
      if (section.type === 'column') {
        columnRun.push(section.items);
        return;
      }
      flushColumns();
      const row = document.createElement('div');
      row.className = 'block-data-row';
      row.style.gridTemplateColumns = `repeat(${section.items.length}, minmax(0, 1fr))`;
      section.items.forEach((item) => {
        const cell = document.createElement('span');
        cell.textContent = item;
        row.append(cell);
      });
      block.append(row);
    });
    flushColumns();
    blockDiagram.append(block);
  });
}

function showDataset(datasetName) {
  const isBlock = datasetName === 'Block';
  const isDiagram = datasetName === 'Diagram';
  const isAlternative = datasetName === 'Alternative';
  catalog.hidden = isBlock || isDiagram || isAlternative;
  blockView.hidden = !isBlock;
  diagramView.hidden = !isDiagram;
  alternativeView.hidden = !isAlternative;
  if (isBlock) renderBlockDiagram();
  if (isDiagram) renderPinoutDiagram();
  if (isAlternative) renderAlternativeFunctions();
}

function switchDataset(datasetName, updateUrl = true) {
  if (!validDatasets.has(datasetName)) return;
  if (datasetName === activeDataset) {
    const currentFamily = new URLSearchParams(window.location.search).get('family');
    if (updateUrl && currentFamily !== datasetName) {
      const url = new URL(window.location.href);
      url.searchParams.set('family', datasetName);
      window.history.pushState({ family: datasetName }, '', url);
    }
    return;
  }
  activeDataset = datasetName;
  familyButtons.forEach((button) => {
    const active = button.dataset.dataset === datasetName;
    button.classList.toggle('active', active);
    button.setAttribute('aria-selected', String(active));
  });
  showDataset(datasetName);
  if (datasetName !== 'Block' && datasetName !== 'Diagram' && datasetName !== 'Alternative') {
    search.value = '';
    packageFilter.value = '';
    sortColumn = datasetName === 'Price' ? 2 : null;
    sortDirection = 1;
    loadChips(datasetName);
  }

  if (updateUrl) {
    const url = new URL(window.location.href);
    url.searchParams.set('family', datasetName);
    window.history.pushState({ family: datasetName }, '', url);
  }
}

search.addEventListener('input', render);
packageFilter.addEventListener('change', render);
familyButtons.forEach((button) => button.addEventListener('click', () => switchDataset(button.dataset.dataset)));
chipPartTabs.addEventListener('click', (event) => {
  const button = event.target.closest('[data-part]');
  if (!button) return;
  activeChipPart = button.dataset.part;
  chipPartTabs.querySelectorAll('[data-part]').forEach((tab) => {
    tab.classList.toggle('active', tab === button);
    tab.setAttribute('aria-selected', String(tab === button));
  });
  packageSelect.value = '';
  renderPinoutDiagram();
});
alternativeChipTabs.addEventListener('click', (event) => {
  const button = event.target.closest('[data-chip]');
  if (!button) return;
  activeAlternativeChip = button.dataset.chip;
  renderAlternativeFunctions();
});
packageSelect.addEventListener('change', renderPinoutDiagram);
window.addEventListener('popstate', () => {
  const family = new URLSearchParams(window.location.search).get('family');
  switchDataset(validDatasets.has(family) ? family : 'CH32V', false);
});
document.addEventListener('keydown', (event) => {
  if (event.key === '/' && !['INPUT', 'TEXTAREA', 'SELECT'].includes(document.activeElement.tagName)) {
    event.preventDefault();
    search.focus();
  }
  if (event.key === 'Escape' && document.activeElement === search) {
    search.value = '';
    render();
    search.blur();
  }
  if (event.key === 'Escape') columnPicker.open = false;
});
document.addEventListener('click', (event) => {
  if (columnPicker.open && !columnPicker.contains(event.target)) columnPicker.open = false;
});

familyButtons.forEach((button) => {
  const active = button.dataset.dataset === activeDataset;
  button.classList.toggle('active', active);
  button.setAttribute('aria-selected', String(active));
});
function renderAlternativeFunctions() {
  alternativeTableBody.replaceChildren();
  alternativeChipTabs.querySelectorAll('[data-chip]').forEach((button) => {
    const active = button.dataset.chip === activeAlternativeChip;
    button.style.cssText = alternativeChipButtonStyle;
    button.classList.toggle('active', active);
    button.setAttribute('aria-selected', String(active));
    button.style.borderColor = active ? 'var(--accent)' : 'var(--line)';
    button.style.backgroundColor = active ? '#243432' : 'var(--surface)';
    button.style.color = active ? 'var(--accent)' : 'var(--text)';
  });
  const columns = alternativeFunctionColumnsByChip[activeAlternativeChip] || [];
  alternativeTableHead.replaceChildren();
  ['Pin', ...columns].forEach((column, index) => {
    const cell = document.createElement('th');
    cell.style.cssText = 'padding:8px;overflow-wrap:anywhere;vertical-align:top;white-space:pre-line;left:auto';
    if (index === 0) cell.style.width = '48px';
    else if (column === 'UART') cell.style.width = '120px';
    else if (['ADC', 'ADC/DAC', 'SYS', 'I2C', 'I2C/I3C', 'SPI', 'SPI/I2S', 'USB', 'ETH', 'DVP', 'OPA', 'CAN', 'CMP'].includes(column)) cell.style.width = '100px';
    cell.textContent = column;
    alternativeTableHead.append(cell);
  });
  const tableWidth = Math.max(900, 48 + columns.reduce((width, column) => width + (column === 'UART' ? 120 : ['ADC', 'ADC/DAC', 'SYS', 'I2C', 'I2C/I3C', 'SPI', 'SPI/I2S', 'USB', 'ETH', 'DVP', 'OPA', 'CAN', 'CMP'].includes(column) ? 100 : 160), 0));
  alternativeTable.style.width = `${tableWidth}px`;
  alternativeTable.style.minWidth = `${tableWidth}px`;
  alternativeNote.textContent = activeAlternativeChip === 'CH32V003' ? 'Note: TIM2_CH1, TIM2_ETR. OPO' : '';
  const pinFunctions = alternativePinFunctionsByChip[activeAlternativeChip] || [];
  pinFunctions.forEach((pin) => {
    const row = document.createElement('tr');
    const pinCell = document.createElement('td');
    pinCell.style.cssText = 'width:48px;height:auto;padding:8px;overflow:visible;overflow-wrap:anywhere;vertical-align:top;white-space:pre-line;line-height:1.45;color:#d5dfd5;position:static;left:auto';
    pinCell.textContent = pin.pin;
    row.append(pinCell);
    columns.forEach((column) => {
      const cell = document.createElement('td');
      cell.style.cssText = 'height:auto;min-width:144px;padding:8px;overflow:visible;overflow-wrap:anywhere;vertical-align:top;white-space:pre-line;line-height:1.45;color:#d5dfd5';
      if (column === 'UART') {
        cell.style.width = '120px';
        cell.style.minWidth = '104px';
      } else if (['ADC', 'ADC/DAC', 'SYS', 'I2C', 'I2C/I3C', 'SPI', 'SPI/I2S', 'USB', 'ETH', 'DVP', 'OPA', 'CAN', 'CMP'].includes(column)) {
        cell.style.width = '100px';
        cell.style.minWidth = '84px';
      }
      const functionKey = column === 'TIM1' ? 'T1' : column === 'TIM2' ? 'TIM' : column;
      let functions = pin.func[functionKey] || '';
      cell.textContent = functions;
      row.append(cell);
    });
    alternativeTableBody.append(row);
  });
}
renderAlternativeFunctions();
showDataset(activeDataset);
if (activeDataset === 'Block') renderBlockDiagram();
else if (activeDataset === 'Diagram') renderPinoutDiagram();
else loadChips(activeDataset);
