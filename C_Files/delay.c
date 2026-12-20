void delay_us(unsigned int dlyus)
{
for(dlyus*=12;dlyus>0;dlyus--);
}
void delay_ms(unsigned int dlyus)
{
for(dlyus*=12000;dlyus>0;dlyus--);
}
void delay_s(unsigned int dlyus)
{
for(dlyus*=12000000;dlyus>0;dlyus--);
}
