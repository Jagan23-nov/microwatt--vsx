-- vsx_unit.vhdl
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.common.all;

entity vsx_unit is
    port (
        ra     : in  std_ulogic_vector(63 downto 0);
        rb     : in  std_ulogic_vector(63 downto 0);
        insn   : in  std_ulogic_vector(31 downto 0);
        result : out std_ulogic_vector(63 downto 0)
    );
end entity vsx_unit;

architecture behaviour of vsx_unit is
begin
    vsx_0: process(all)
    begin
        case insn(1 downto 0) is

            when "00" =>  -- INSN_vsx_vaddubm: add bytes modulo (wrap)
                for i in 7 downto 0 loop
                    result(8*i+7 downto 8*i) <=
                        std_ulogic_vector(
                            unsigned(ra(8*i+7 downto 8*i)) +
                            unsigned(rb(8*i+7 downto 8*i))
                        );
                end loop;

            when "01" =>  -- INSN_vsx_vsububm: subtract bytes modulo
                for i in 7 downto 0 loop
                    result(8*i+7 downto 8*i) <=
                        std_ulogic_vector(
                            unsigned(ra(8*i+7 downto 8*i)) -
                            unsigned(rb(8*i+7 downto 8*i))
                        );
                end loop;

            when "10" =>  -- INSN_vsx_vand: bitwise AND
                result <= ra and rb;

            when others => -- INSN_vsx_vor: bitwise OR
                result <= ra or rb;

        end case;
    end process;
end behaviour;
